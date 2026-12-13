/*
 * ilbm.c - RoboVac's own IFF ILBM picture reader.
 *
 * The pictures used to come through datatypes.library, which tied the game
 * to OS 3.2's picture classes (Workbench 3.1's datatypes can't read them and
 * the OS 3.2 PNG/ILBM path crashed on a 68000). This reads the few ILBMs the
 * game ships (tiles/ *.iff) itself: BMHD, CMAP and a BODY that is plain or
 * ByteRun1-packed, with or without a mask plane. It needs nothing beyond
 * exec, dos and graphics, so the game runs from Kickstart 2.04 up.
 *
 * Its calls stand in for the datatypes ones the loaders used: LoadPicture
 * for NewDTObject, PictureAttrs (the same PDTA_ tags) for GetDTAttrs, and
 * FreePicture for DisposeDTObject.
 *
 * AllocBitMap and FreeBitMap are graphics V39 (OS 3.0); on Kickstart 2.x
 * RVAllocBitMap builds the same bitmap from AllocRaster planes.
 */

#include <stdarg.h>

/* ---- Bitmaps on any Kickstart ------------------------------------------- */

static BOOL GfxHasAllocBitMap(void)
{
    return GfxBase && GfxBase->LibNode.lib_Version >= 39;
}

static struct BitMap *RVAllocBitMap(ULONG width, ULONG height, ULONG depth,
                                    ULONG flags, struct BitMap *friend)
{
    struct BitMap *bm;
    UWORD i;

    if (GfxHasAllocBitMap()) return AllocBitMap(width, height, depth, flags, friend);

    if (depth > 8) return NULL;
    bm = (struct BitMap *)AllocMem(sizeof(struct BitMap), MEMF_PUBLIC | MEMF_CLEAR);
    if (!bm) return NULL;
    InitBitMap(bm, (BYTE)depth, (UWORD)width, (UWORD)height);
    for (i = 0; i < depth; i++) {
        bm->Planes[i] = (PLANEPTR)AllocRaster((UWORD)width, (UWORD)height);
        if (!bm->Planes[i]) {
            while (i > 0) {
                i--;
                FreeRaster(bm->Planes[i], (UWORD)width, (UWORD)height);
            }
            FreeMem(bm, sizeof(struct BitMap));
            return NULL;
        }
        /* (always cleared: the callers ask for BMF_CLEAR or overwrite it) */
        BltClear(bm->Planes[i], (ULONG)bm->BytesPerRow * height, 1);
    }
    return bm;
}

static void PixelForget(struct BitMap *bm);

static void RVFreeBitMap(struct BitMap *bm)
{
    UWORD i, width;

    if (!bm) return;
    PixelForget(bm);
    if (GfxHasAllocBitMap()) {
        FreeBitMap(bm);
        return;
    }
    WaitBlit();
    width = (UWORD)(bm->BytesPerRow * 8);
    for (i = 0; i < bm->Depth; i++)
        if (bm->Planes[i]) FreeRaster(bm->Planes[i], width, bm->Rows);
    FreeMem(bm, sizeof(struct BitMap));
}

#undef AllocBitMap
#undef FreeBitMap
#define AllocBitMap(w, h, d, f, fr) RVAllocBitMap((w), (h), (d), (f), (fr))
#define FreeBitMap(bm) RVFreeBitMap(bm)

/* ---- The ILBM reader ------------------------------------------------------ */

typedef struct Picture {
    struct BitMapHeader bmhd;
    struct BitMap *bm;
    ULONG cregs[3 * 256];      /* 32-bit left-justified R, G, B, as datatypes gives */
    ULONG numColors;
} Picture;

static ULONG IlbmLong(const UBYTE *p)
{
    return ((ULONG)p[0] << 24) | ((ULONG)p[1] << 16) | ((ULONG)p[2] << 8) | p[3];
}

static UWORD IlbmWord(const UBYTE *p)
{
    return (UWORD)(((UWORD)p[0] << 8) | p[1]);
}

/* Unpack one row of `bytes` bytes of a plane from a ByteRun1 or plain BODY;
 * returns the new read position, or 0 past the end of the data. */
static const UBYTE *IlbmRow(const UBYTE *src, const UBYTE *end, UBYTE *dst,
                            UWORD bytes, UBYTE compression)
{
    UWORD done = 0;

    if (!compression) {
        if (src + bytes > end) return NULL;
        if (dst) CopyMem((APTR)src, dst, bytes);
        return src + bytes;
    }
    while (done < bytes) {
        BYTE n;
        if (src >= end) return NULL;
        n = (BYTE)*src++;
        if (n >= 0) {
            UWORD count = (UWORD)n + 1;
            if (done + count > bytes || src + count > end) return NULL;
            if (dst) CopyMem((APTR)src, dst + done, count);
            src += count;
            done += count;
        } else if (n != -128) {
            UWORD count = (UWORD)(-n) + 1;
            if (done + count > bytes || src >= end) return NULL;
            if (dst) {
                UWORD k;
                for (k = 0; k < count; k++) dst[done + k] = *src;
            }
            src++;
            done += count;
        }
    }
    return src;
}

static void FreePicture(Picture *pic)
{
    if (!pic) return;
    if (pic->bm) FreeBitMap(pic->bm);
    FreeMem(pic, sizeof(Picture));
}

static Picture *LoadPicture(CONST_STRPTR path)
{
    BPTR fh;
    LONG size;
    UBYTE *file = NULL;
    Picture *pic = NULL;
    const UBYTE *p, *end, *body = NULL;
    ULONG bodySize = 0;
    BOOL haveHeader = FALSE;

    fh = Open((STRPTR)path, MODE_OLDFILE);
    if (!fh) return NULL;
    Seek(fh, 0, OFFSET_END);
    size = Seek(fh, 0, OFFSET_BEGINNING);
    if (size < 12 || size > 1024L * 1024L) goto fail;
    file = (UBYTE *)AllocMem((ULONG)size, MEMF_PUBLIC);
    if (!file || Read(fh, file, size) != size) goto fail;
    Close(fh);
    fh = 0;

    if (IlbmLong(file) != 0x464F524DUL /* FORM */ || IlbmLong(file + 8) != 0x494C424DUL /* ILBM */)
        goto fail;
    pic = (Picture *)AllocMem(sizeof(Picture), MEMF_PUBLIC | MEMF_CLEAR);
    if (!pic) goto fail;

    p = file + 12;
    end = file + size;
    while (p + 8 <= end) {
        ULONG id = IlbmLong(p), len = IlbmLong(p + 4);
        const UBYTE *data = p + 8;
        if (data + len > end) break;
        if (id == 0x424D4844UL /* BMHD */ && len >= 20) {
            pic->bmhd.bmh_Width = IlbmWord(data);
            pic->bmhd.bmh_Height = IlbmWord(data + 2);
            pic->bmhd.bmh_Left = (WORD)IlbmWord(data + 4);
            pic->bmhd.bmh_Top = (WORD)IlbmWord(data + 6);
            pic->bmhd.bmh_Depth = data[8];
            pic->bmhd.bmh_Masking = data[9];
            pic->bmhd.bmh_Compression = data[10];
            pic->bmhd.bmh_Transparent = IlbmWord(data + 12);
            pic->bmhd.bmh_XAspect = data[14];
            pic->bmhd.bmh_YAspect = data[15];
            pic->bmhd.bmh_PageWidth = (WORD)IlbmWord(data + 16);
            pic->bmhd.bmh_PageHeight = (WORD)IlbmWord(data + 18);
            haveHeader = TRUE;
        } else if (id == 0x434D4150UL /* CMAP */) {
            ULONG i, n = len / 3;
            if (n > 256) n = 256;
            for (i = 0; i < n * 3; i++) {
                ULONG v = data[i];
                pic->cregs[i] = (v << 24) | (v << 16) | (v << 8) | v;
            }
            pic->numColors = n;
        } else if (id == 0x424F4459UL /* BODY */) {
            body = data;
            bodySize = len;
        }
        p = data + len + (len & 1);
    }
    if (!haveHeader || !body || !pic->bmhd.bmh_Width || !pic->bmhd.bmh_Height ||
        !pic->bmhd.bmh_Depth || pic->bmhd.bmh_Depth > 8 || pic->bmhd.bmh_Compression > 1)
        goto fail;

    pic->bm = AllocBitMap(pic->bmhd.bmh_Width, pic->bmhd.bmh_Height, pic->bmhd.bmh_Depth,
                          BMF_CLEAR, NULL);
    if (!pic->bm) goto fail;
    {
        UWORD rowBytes = (UWORD)(((pic->bmhd.bmh_Width + 15) >> 4) << 1);
        UWORD y, plane;
        const UBYTE *src = body, *bodyEnd = body + bodySize;
        BOOL masked = pic->bmhd.bmh_Masking == 1;   /* mskHasMask: one extra plane per row */
        for (y = 0; y < pic->bmhd.bmh_Height; y++) {
            for (plane = 0; plane < pic->bmhd.bmh_Depth + (masked ? 1 : 0); plane++) {
                UBYTE *dst = plane < pic->bmhd.bmh_Depth ?
                    (UBYTE *)pic->bm->Planes[plane] + (ULONG)y * pic->bm->BytesPerRow : NULL;
                src = IlbmRow(src, bodyEnd, dst, rowBytes, pic->bmhd.bmh_Compression);
                if (!src) goto fail;
            }
        }
    }
    FreeMem(file, (ULONG)size);
    return pic;

fail:
    if (fh) Close(fh);
    if (file) FreeMem(file, (ULONG)size);
    FreePicture(pic);
    return NULL;
}

/* GetDTAttrs's part that the loaders use: pairs of a PDTA_ tag and where to
 * put it, ending with TAG_DONE. Returns how many were filled in. */
static ULONG PictureAttrs(Picture *pic, ...)
{
    va_list ap;
    ULONG tag, count = 0;

    if (!pic) return 0;
    va_start(ap, pic);
    while ((tag = va_arg(ap, ULONG)) != TAG_DONE) {
        ULONG where = va_arg(ap, ULONG);
        if (tag == PDTA_BitMapHeader) { *(struct BitMapHeader **)where = &pic->bmhd; count++; }
        else if (tag == PDTA_BitMap || tag == PDTA_DestBitMap) { *(struct BitMap **)where = pic->bm; count++; }
        else if (tag == PDTA_CRegs) { *(ULONG **)where = pic->cregs; count++; }
        else if (tag == PDTA_NumColors) { *(ULONG *)where = pic->numColors; count++; }
    }
    va_end(ap);
    return count;
}

/* ---- Pixels without the OS's per-pixel calls -------------------------------
 * The robots' rotated, scaled and carousel frames are built at start-up a
 * pixel at a time. graphics.library's ReadPixel/WritePixel cost thousands
 * of cycles each on a 68000: an A500 sat on a black screen for about 85
 * seconds. For a RastPort on a plain planar bitmap (no layer: the caches
 * and pictures), these read and write the planes directly, honouring the
 * RastPort's write mask; anything else (a window, a graphics card bitmap)
 * still goes through the OS. */
/* A few bitmaps are used at once (source, image and mask), so remember the
 * verdict for the last four. A native planar bitmap has its planes in chip
 * RAM; a graphics card's bitmap lives in its own memory. */
#define PIXEL_SEEN 4
static struct BitMap *pixelSeen[PIXEL_SEEN];
static BOOL pixelSeenPlanar[PIXEL_SEEN];
static UWORD pixelSeenNext;

static BOOL PixelDirect(struct RastPort *rp)
{
    struct BitMap *bm;
    UWORD i;
    if (!rp || rp->Layer || !(bm = rp->BitMap)) return FALSE;
    for (i = 0; i < PIXEL_SEEN; i++)
        if (pixelSeen[i] == bm) return pixelSeenPlanar[i];
    i = pixelSeenNext;
    pixelSeenNext = (UWORD)((pixelSeenNext + 1) % PIXEL_SEEN);
    pixelSeen[i] = bm;
    pixelSeenPlanar[i] = bm->Depth >= 1 && bm->Depth <= 8 && bm->Planes[0] &&
                         (TypeOfMem(bm->Planes[0]) & MEMF_CHIP) != 0;
    return pixelSeenPlanar[i];
}

/* (a bitmap freed and another allocated at the same address must not
 * inherit a stale verdict: RVFreeBitMap forgets it) */
static void PixelForget(struct BitMap *bm)
{
    UWORD i;
    for (i = 0; i < PIXEL_SEEN; i++)
        if (pixelSeen[i] == bm) pixelSeen[i] = NULL;
}

static LONG RVReadPixel(struct RastPort *rp, LONG x, LONG y)
{
    struct BitMap *bm;
    ULONG offset;
    UBYTE bit;
    LONG pen = 0;
    WORD i;

    if (!PixelDirect(rp)) return ReadPixel(rp, x, y);
    bm = rp->BitMap;
    if (x < 0 || y < 0 || x >= (LONG)bm->BytesPerRow * 8 || y >= bm->Rows) return -1;
    WaitBlit();
    offset = (ULONG)y * bm->BytesPerRow + (ULONG)(x >> 3);
    bit = (UBYTE)(0x80 >> (x & 7));
    for (i = bm->Depth - 1; i >= 0; i--) {
        pen <<= 1;
        if (bm->Planes[i] && (((UBYTE *)bm->Planes[i])[offset] & bit)) pen |= 1;
    }
    return pen;
}

static LONG RVWritePixel(struct RastPort *rp, LONG x, LONG y)
{
    struct BitMap *bm;
    ULONG offset;
    UBYTE bit, pen, mask;
    WORD i;

    if (!PixelDirect(rp)) return WritePixel(rp, x, y);
    bm = rp->BitMap;
    if (x < 0 || y < 0 || x >= (LONG)bm->BytesPerRow * 8 || y >= bm->Rows) return -1;
    WaitBlit();
    offset = (ULONG)y * bm->BytesPerRow + (ULONG)(x >> 3);
    bit = (UBYTE)(0x80 >> (x & 7));
    pen = (UBYTE)rp->FgPen;
    mask = rp->Mask;
    for (i = 0; i < bm->Depth; i++) {
        UBYTE *p;
        if (!(mask & (1 << i)) || !bm->Planes[i]) continue;
        p = (UBYTE *)bm->Planes[i] + offset;
        if (pen & (1 << i)) *p |= bit;
        else *p &= (UBYTE)~bit;
    }
    return 0;
}

#undef ReadPixel
#undef WritePixel
#define ReadPixel(rp, x, y) RVReadPixel((rp), (x), (y))
#define WritePixel(rp, x, y) RVWritePixel((rp), (x), (y))

/* ---- Blocks of pixels, a byte per pixel ------------------------------------
 * Even a direct per-pixel write costs about 140 us on a 7 MHz 68000 (and
 * SetAPen about 100 us), and start-up builds some 150,000 pixels of rotated
 * and scaled robots: well over a minute on an A500. The builders now work in
 * a chunky buffer (a byte per pixel) and these move whole blocks between
 * that and a planar bitmap, a byte of 8 pixels per plane at a time. They
 * need a native planar bitmap (PixelDirect's test); the callers fall back
 * to the per-pixel calls otherwise. */
static BOOL BlockPlanar(struct BitMap *bm)
{
    struct RastPort rp;
    InitRastPort(&rp);
    rp.BitMap = bm;
    return PixelDirect(&rp);
}

/* w x h pens from (x0, y0) of bm into out (w * h bytes, row by row). */
static void ChunkyRead(struct BitMap *bm, WORD x0, WORD y0, WORD w, WORD h, UBYTE *out)
{
    WORD x, y, p;
    WaitBlit();
    for (y = 0; y < h; y++) {
        ULONG row = (ULONG)(y0 + y) * bm->BytesPerRow;
        for (x = 0; x < w; x++) {
            WORD sx = x0 + x;
            UBYTE bit = (UBYTE)(0x80 >> (sx & 7)), pen = 0;
            ULONG off = row + (ULONG)(sx >> 3);
            for (p = bm->Depth - 1; p >= 0; p--) {
                pen <<= 1;
                if (((UBYTE *)bm->Planes[p])[off] & bit) pen |= 1;
            }
            *out++ = pen;
        }
    }
}

/* For the conversion: each pen's plane bits spread one per byte lane
 * (planes 0-3 in the first ULONG, 4-7 in the second), so shifting a pair
 * of accumulators left once per pixel and or-ing these in builds the
 * plane bytes of 8 pixels at once. */
static ULONG penSpreadLo[256], penSpreadHi[256];
static BOOL penSpreadReady;

static void PenSpreadInit(void)
{
    UWORD pen, p;
    for (pen = 0; pen < 256; pen++) {
        ULONG lo = 0, hi = 0;
        for (p = 0; p < 4; p++) {
            if (pen & (1 << p)) lo |= 1UL << (24 - 8 * p);
            if (pen & (1 << (p + 4))) hi |= 1UL << (24 - 8 * p);
        }
        penSpreadLo[pen] = lo;
        penSpreadHi[pen] = hi;
    }
    penSpreadReady = TRUE;
}

/* The w x h pens in `pens` into bm at (x0, y0), only where keep[i] is
 * non-zero (keep NULL: everywhere); other pixels are left as they were. */
static void ChunkyWriteMasked(struct BitMap *bm, struct BitMap *maskBM, WORD x0, WORD y0,
                              WORD w, WORD h, const UBYTE *pens, const UBYTE *keep);

static void ChunkyWrite(struct BitMap *bm, WORD x0, WORD y0, WORD w, WORD h,
                        const UBYTE *pens, const UBYTE *keep)
{
    ChunkyWriteMasked(bm, NULL, x0, y0, w, h, pens, keep);
}

/* As ChunkyWrite, and when maskBM is given its first plane gets, in the same
 * pass, 1 for every pixel written and 0 for the others in the block. */
static void ChunkyWriteMasked(struct BitMap *bm, struct BitMap *maskBM, WORD x0, WORD y0,
                              WORD w, WORD h, const UBYTE *pens, const UBYTE *keep)
{
    WORD y, depth = bm->Depth > 8 ? 8 : bm->Depth;
    if (!penSpreadReady) PenSpreadInit();
    WaitBlit();
    for (y = 0; y < h; y++) {
        ULONG row = (ULONG)(y0 + y) * bm->BytesPerRow;
        ULONG maskRow = maskBM ? (ULONG)(y0 + y) * maskBM->BytesPerRow : 0;
        const UBYTE *pr = pens + (LONG)y * w, *kr = keep ? keep + (LONG)y * w : NULL;
        WORD col = x0 >> 3, lastCol = (WORD)((x0 + w - 1) >> 3);
        WORD x = (WORD)(col * 8) - x0;               /* pixel of the byte's first bit */
        for (; col <= lastCol; col++) {
            ULONG lo = 0, hi = 0;
            UBYTE wmask = 0, inBlock = 0;
            WORD b, p;
            for (b = 0; b < 8; b++, x++) {
                lo <<= 1;
                hi <<= 1;
                wmask <<= 1;
                inBlock <<= 1;
                if (x < 0 || x >= w) continue;
                inBlock |= 1;
                if (kr && !kr[x]) continue;
                lo |= penSpreadLo[pr[x]];
                hi |= penSpreadHi[pr[x]];
                wmask |= 1;
            }
            if (maskBM && inBlock) {
                UBYTE *m = (UBYTE *)maskBM->Planes[0] + maskRow + (ULONG)col;
                *m = (UBYTE)((*m & (UBYTE)~inBlock) | wmask);
            }
            if (!wmask) continue;
            for (p = 0; p < depth; p++) {
                UBYTE *d = (UBYTE *)bm->Planes[p] + row + (ULONG)col;
                UBYTE v = (UBYTE)(p < 4 ? lo >> (24 - 8 * p) : hi >> (24 - 8 * (p - 4)));
                *d = (UBYTE)((*d & (UBYTE)~wmask) | (v & wmask));
            }
        }
    }
}
