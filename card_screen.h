/* A graphics card screen for a game that draws in bitplanes.
 *
 * The game draws in planes in ordinary memory, as ever; card_show turns
 * them into the card's pixels and copies them over, one or two pixels for
 * each. A copper sky (one colour with another value on each line) becomes
 * a pen of its own for each line: card.row_pen, for the pixels in sky_pen.
 *
 * card_want: CARD_AUTO goes to the card when the Workbench is on one, and
 * comes back if copying is too slow (Picasso96 can show its modes on the
 * Amiga's own chips, a few pictures a second); CARD_NEVER and CARD_ALWAYS
 * are the options NATIVE and RTG. Needs Kickstart 3.0 and
 * cybergraphics.library, which Picasso96 has too. */
#ifndef CARD_SCREEN_H
#define CARD_SCREEN_H
#include "native_screen.h"
#include <cybergraphx/cybergraphics.h>
#include <dos/dos.h>
#include <intuition/intuitionbase.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>
#include <proto/cybergraphics.h>
#include <proto/dos.h>
#include <proto/icon.h>

enum { CARD_AUTO, CARD_NEVER, CARD_ALWAYS };
enum { CARD_LINES = 544, CARD_ROW = 704 }; /* the biggest picture */
static int card_want = CARD_AUTO, card_failed;
static struct {
    struct Screen *screen;
    int w, h, scale, x, y;      /* the picture, how much bigger, and where */
    UBYTE *pixels;
    ULONG *was;                 /* the planes of what is on the screen */
    int all;
    UBYTE sky_on, sky_pen, row_pen[CARD_LINES];
} card;
static ULONG card_spread[256][2]; /* eight bits, a byte each */
struct Library *CyberGfxBase;

static int card_same(const char *a, const char *b)
{
    for (; *a && *b; a++, b++)
        if ((*a >= 'a' && *a <= 'z' ? *a - 32 : *a) != *b) return 0;
    return !*a && !*b;
}
/* NATIVE or RTG, from the Shell or a ToolType: 1 if it was one of them */
static int card_option(const char *word)
{
    if (card_same(word, "NATIVE")) card_want = CARD_NEVER;
    else if (card_same(word, "RTG")) card_want = CARD_ALWAYS;
    else return 0;
    return 1;
}
static int card_mode_is(ULONG id)
{
    struct DisplayInfo info;
    if (id == (ULONG)INVALID_ID) return 0;
    /* (Picasso96 doesn't call its modes foreign, but they're beyond ours) */
    return GetDisplayInfoData(NULL, (UBYTE *)&info, sizeof(info), DTAG_DISP, id) && !info.NotAvailable &&
           ((info.PropertyFlags & DIPF_IS_FOREIGN) || (id & MONITOR_ID_MASK) > DBLPAL_MONITOR_ID);
}
static int card_workbench(void)
{
    ULONG id = INVALID_ID, lock = LockIBase(0);
    struct Screen *s;
    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen)
        if ((s->Flags & SCREENTYPE) == WBENCHSCREEN) { id = GetVPModeID(&s->ViewPort); break; }
    UnlockIBase(lock);
    return card_mode_is(id);
}
/* Should the game go to the card? */
static int card_wanted(void)
{
    if (card_failed || card_want == CARD_NEVER || GfxBase->LibNode.lib_Version < 39) return 0;
    return card_want == CARD_ALWAYS || card_workbench();
}
/* The 256-colour mode that a picture of this size fills best, as it is or
 * twice as big; of two as good, the smaller. */
static ULONG card_mode(int w, int h, int *mw, int *mh, int *scale)
{
    ULONG id = INVALID_ID, best = INVALID_ID, best_cover = 0, best_area = 0;
    while ((id = NextDisplayInfo(id)) != (ULONG)INVALID_ID) {
        struct DimensionInfo d;
        ULONG area, cover;
        int nw, nh, k;
        if (!card_mode_is(id)) continue;
        if (!GetDisplayInfoData(NULL, (UBYTE *)&d, sizeof(d), DTAG_DIMS, id) || d.MaxDepth != 8) continue;
        nw = d.Nominal.MaxX - d.Nominal.MinX + 1; nh = d.Nominal.MaxY - d.Nominal.MinY + 1;
        if (nw < w || nh < h) continue;
        k = w * 2 <= nw && h * 2 <= nh && w * 2 <= CARD_ROW && h * 2 <= CARD_LINES ? 2 : 1;
        area = (ULONG)nw * (ULONG)nh;
        cover = (ULONG)(w * k) * (ULONG)(h * k) / (area / 1024 ? area / 1024 : 1);
        if (cover > best_cover || (cover == best_cover && area < best_area)) {
            best = id; best_cover = cover; best_area = area;
            *mw = nw; *mh = nh; *scale = k;
        }
    }
    return best;
}
static void card_close(void)
{
    if (card.screen) CloseScreen(card.screen);
    if (card.pixels) FreeVec(card.pixels);
    if (card.was) FreeVec(card.was);
    if (CyberGfxBase) CloseLibrary(CyberGfxBase);
    card.screen = NULL; card.pixels = NULL; card.was = NULL; CyberGfxBase = NULL; card.sky_on = 0;
}
/* Eight pixels (a byte from each plane), as they are or twice as big */
static inline ULONG *card_eight(ULONG *to, ULONG a, ULONG b, ULONG c, ULONG d, ULONG e, ULONG more)
{
    ULONG others = b | c | d | e, hi = card_spread[a][0], lo = card_spread[a][1];
    if (others) {
        hi |= card_spread[b][0] << 1 | card_spread[c][0] << 2 | card_spread[d][0] << 3 | card_spread[e][0] << 4;
        lo |= card_spread[b][1] << 1 | card_spread[c][1] << 2 | card_spread[d][1] << 3 | card_spread[e][1] << 4;
    }
    if (more) {
        ULONG sky = card.sky_pen ? a & ~others : ~(a | others) & 255;
        if (sky) { hi += card_spread[sky][0] * more; lo += card_spread[sky][1] * more; }
    }
    if (card.scale == 1) { *to++ = hi; *to++ = lo; }
    else {
        ULONG v = hi >> 16;
        *to++ = (v >> 8) * 0x01010000UL | (v & 255) * 0x0101UL; v = hi & 0xffff;
        *to++ = (v >> 8) * 0x01010000UL | (v & 255) * 0x0101UL; v = lo >> 16;
        *to++ = (v >> 8) * 0x01010000UL | (v & 255) * 0x0101UL; v = lo & 0xffff;
        *to++ = (v >> 8) * 0x01010000UL | (v & 255) * 0x0101UL;
    }
    return to;
}
static void card_copy(int y0, int y1)
{
    int wide = card.w * card.scale;
    if (y0 < y1) WritePixelArray(card.pixels, 0, y0 * card.scale, wide, &card.screen->RastPort,
                                 card.x, card.y + y0 * card.scale, wide, (y1 - y0) * card.scale, RECTFMT_LUT8);
}
/* Lines y0 to y1 of the picture, on the screen: 32 pixels at a time, and
 * only what isn't as it was. card.all = 1: all of it (the sky has changed). */
static void card_show(const struct BitMap *bm, int y0, int y1)
{
    static const ULONG none[CARD_ROW / 32];
    int wide = card.w * card.scale, longs = card.w / 32, each = 8 * card.scale, y, i, k, from = -1, all = card.all;
    if (y0 < 0) y0 = 0;
    if (y1 > card.h) y1 = card.h;
    for (y = y0; y < y1; y++) {
        const ULONG *p[5];
        ULONG *to = (ULONG *)(card.pixels + (ULONG)(y * card.scale) * wide), *start = to, *was = card.was + (ULONG)y * longs * 5;
        ULONG more = card.sky_on ? (ULONG)(card.row_pen[y] - card.sky_pen) : 0;
        int changed = 0;
        for (i = 0; i < 5; i++) p[i] = i < bm->Depth ? (const ULONG *)(bm->Planes[i] + (ULONG)y * bm->BytesPerRow) : none;
        for (i = 0; i < longs; i++, was += 5) {
            ULONG a = *p[0]++, b = *p[1]++, c = *p[2]++, d = *p[3]++, e = *p[4]++;
            if (!((a ^ was[0]) | (b ^ was[1]) | (c ^ was[2]) | (d ^ was[3]) | (e ^ was[4])) && !all) { to += each; continue; }
            was[0] = a; was[1] = b; was[2] = c; was[3] = d; was[4] = e; changed = 1;
            if (!(a | b | c | d | e)) {
                ULONG v = card.sky_pen ? 0 : more * 0x01010101UL;
                for (k = 0; k < each; k += 4) { *to++ = v; *to++ = v; *to++ = v; *to++ = v; }
                continue;
            }
            for (k = 24; k >= 0; k -= 8) to = card_eight(to, a >> k & 255, b >> k & 255, c >> k & 255, d >> k & 255, e >> k & 255, more);
        }
        if (changed) {
            if (card.scale == 2) CopyMem(start, (UBYTE *)start + wide, wide);
            if (from < 0) from = y;
        } else if (from >= 0) { card_copy(from, y); from = -1; }
    }
    if (from >= 0) card_copy(from, y1);
    if (y0 == 0 && y1 == card.h) card.all = 0;
}
/* A picture in ordinary memory: its planes follow each other. */
static int card_page(struct BitMap *bm, int w, int h, int depth)
{
    ULONG size = RASSIZE(w, h);
    int i;
    InitBitMap(bm, depth, w, h);
    bm->Planes[0] = AllocVec(size * depth, MEMF_ANY | MEMF_CLEAR);
    if (!bm->Planes[0]) return 0;
    for (i = 1; i < depth; i++) bm->Planes[i] = bm->Planes[0] + size * i;
    return 1;
}
static void card_free_page(struct BitMap *bm) { if (bm->Planes[0]) FreeVec(bm->Planes[0]); bm->Planes[0] = NULL; }
static LONG card_time(void) { struct DateStamp t; DateStamp(&t); return t.ds_Minute * 3000 + t.ds_Tick; }

/* A screen on the card for a w x h picture, or NULL. */
static struct Screen *card_open(int w, int h, const char *title)
{
    ULONG id;
    int mw = 0, mh = 0, i, k;

    if (w > CARD_ROW || h > CARD_LINES || w & 31) return NULL;
    CyberGfxBase = OpenLibrary((CONST_STRPTR)"cybergraphics.library", 40);
    if (!CyberGfxBase) return NULL;
    id = card_mode(w, h, &mw, &mh, &card.scale);
    if (id != (ULONG)INVALID_ID)
        card.screen = OpenScreenTags(NULL, SA_DisplayID, id, SA_Width, mw, SA_Height, mh, SA_Depth, 8,
                                     SA_Type, CUSTOMSCREEN, SA_Quiet, TRUE, SA_ShowTitle, FALSE,
                                     SA_Draggable, FALSE, SA_Title, (ULONG)title, TAG_DONE);
    if (!card.screen || !native_on_card(card.screen)) { card_close(); return NULL; }
    card.w = w; card.h = h;
    card.x = (card.screen->Width - w * card.scale) / 2; card.y = (card.screen->Height - h * card.scale) / 2;
    card.pixels = AllocVec((ULONG)(w * card.scale) * (h * card.scale), MEMF_ANY | MEMF_CLEAR);
    card.was = AllocVec((ULONG)(w / 32) * 20 * h, MEMF_ANY | MEMF_CLEAR);
    card.all = 1;
    if (!card.pixels || !card.was) { card_close(); return NULL; }
    if (!card_spread[1][1])
        for (i = 0; i < 256; i++) for (k = 0; k < 8; k++)
            if (i >> (7 - k) & 1) card_spread[i][k >> 2] |= 1UL << (24 - 8 * (k & 3));
    SetRGB4(&card.screen->ViewPort, 0, 0, 0, 0);
    if (card_want == CARD_AUTO) {                /* over a fifth of a second for five: too slow to play */
        struct BitMap bm;
        LONG since;
        if (!card_page(&bm, w, h, 5)) { card_close(); return NULL; }
        since = card_time();
        for (i = 0; i < 5; i++) { card.all = 1; card_show(&bm, 0, h); }
        since = card_time() - since;
        card_free_page(&bm); card.all = 1;
        if (since > 10) { card_close(); return NULL; }
    }
    return card.screen;
}

/* Started from Workbench: NATIVE or RTG among the icon's ToolTypes */
__attribute__((unused)) static void card_tooltypes(void)
{
    extern struct WBStartup *_WBenchMsg;
    extern struct Library *IconBase;
    struct DiskObject *icon;
    BPTR old;
    char **t;
    if (!_WBenchMsg || !(IconBase = OpenLibrary((CONST_STRPTR)"icon.library", 36))) return;
    old = CurrentDir(_WBenchMsg->sm_ArgList->wa_Lock);
    icon = GetDiskObject(_WBenchMsg->sm_ArgList->wa_Name);
    CurrentDir(old);
    if (icon) {
        for (t = (char **)icon->do_ToolTypes; t && *t; t++) card_option(*t);
        FreeDiskObject(icon);
    }
    CloseLibrary(IconBase); IconBase = NULL;
}
#endif
