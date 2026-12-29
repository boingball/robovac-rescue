/* The boingball.uk screen, for a moment before the game's own opens. Any
 * key, click or fire skips it. On the Amiga's own chips its sky is a copper
 * list; on a graphics card each line has a pen. */
#ifndef BRAND_SHOW_H
#define BRAND_SHOW_H
#include "brand.h"
#include "card_screen.h"
#include <graphics/copper.h>
#include <graphics/gfxmacros.h>
#include <graphics/videocontrol.h>
#include <hardware/custom.h>
#include <string.h>

static void brand_draw(struct BitMap *b, int top, const uint8_t *r)
{
    int x, y, i, p;
    for (y = 0; y < BRAND_LINES; y++) for (x = 0; x < 320;) {
        int pen = *r & 31, n = pen ? (*r++ >> 5) + 1 : (r++, *r++);
        if (pen) for (i = x; i < x + n; i++) for (p = 0; p < 5; p++)
            if (pen >> p & 1) b->Planes[p][(top + y) * b->BytesPerRow + (i >> 3)] |= (UBYTE)(128 >> (i & 7));
        x += n;
    }
}
static void brand_wait(struct Screen *s)
{
    UWORD *blank = AllocMem(12, MEMF_CHIP | MEMF_CLEAR);
    struct IntuiMessage *m;
    LONG since = card_time();
    int over = 0;
    struct Window *w = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Width, s->Width, WA_Height, s->Height,
        WA_Borderless, TRUE, WA_Backdrop, TRUE, WA_Activate, TRUE, WA_RMBTrap, TRUE, WA_NoCareRefresh, TRUE,
        WA_BackFill, (ULONG)LAYERS_NOBACKFILL, WA_IDCMP, IDCMP_RAWKEY | IDCMP_MOUSEBUTTONS, TAG_DONE);
    if (w && blank) SetPointer(w, blank, 1, 16, 0, 0);
    ScreenToFront(s);
    while (!over && (ULONG)(card_time() - since) < 125) {
        over = !(*(volatile UBYTE *)0xbfe001 & 0x80);            /* fire in port 2 */
        while (w && (m = (struct IntuiMessage *)GetMsg(w->UserPort))) { over |= !(m->Code & 128); ReplyMsg((struct Message *)m); }
        WaitTOF();
    }
    if (w) { if (blank) ClearPointer(w); CloseWindow(w); }
    if (blank) FreeMem(blank, 12);
}
static int brand_on_card(const char *title, const uint32_t *pal, const uint32_t *sky, const uint8_t *runs)
{
    struct BitMap bm;
    struct ViewPort *vp;
    int i, pen = 31;
    uint32_t last = 0xffffffff;

    if (!card_open(320, 240, title)) return 0;
    if (!card_page(&bm, 320, 240, 5)) { card_close(); return 0; }
    vp = &card.screen->ViewPort;
#define BRAND_PEN(n, c) SetRGB32(vp, n, ((c) >> 16 & 255) * 0x01010101UL, ((c) >> 8 & 255) * 0x01010101UL, ((c) & 255) * 0x01010101UL)
    for (i = 0; i < BRAND_PENS; i++) BRAND_PEN(i + 1, pal[i]);
    for (i = 0; i < 240; i++) {
        uint32_t c = sky[i * BRAND_LINES / 240];
        if (c != last && pen < 255) { pen++; BRAND_PEN(pen, c); last = c; }
        card.row_pen[i] = (UBYTE)pen;
    }
    card.sky_pen = 0; card.sky_on = 1;
    brand_draw(&bm, 20, runs);
    card_show(&bm, 0, 240);
    brand_wait(card.screen);
    card_free_page(&bm); card_close();
    return 1;
}
static void brand_show(const char *title, const uint32_t *pal, const uint32_t *sky, const uint8_t *runs)
{
    extern struct Custom custom;
    int h = GfxBase->DisplayFlags & PAL ? 256 : 200, i, y, new_enough = GfxBase->LibNode.lib_Version >= 39;
    int fine = new_enough && (GfxBase->ChipRevBits0 & GFXF_AA_ALICE);
    struct UCopList *cop;
    struct Screen *s;
    struct TagItem clip[] = { { VTAG_USERCLIP_SET, TRUE }, { VTAG_END_CM, 0 } };
    struct TagItem tags[] = { { SA_Width, 320 }, { SA_Height, h }, { SA_Depth, 5 }, { SA_DisplayID, LORES_KEY },
        { SA_Type, CUSTOMSCREEN }, { SA_Quiet, TRUE }, { SA_ShowTitle, FALSE }, { SA_Draggable, FALSE },
        { SA_Behind, TRUE }, { SA_Title, (ULONG)title }, { TAG_DONE, 0 } };

    if (card_wanted() && brand_on_card(title, pal, sky, runs)) return;
    s = native_open(tags, 320, h, 5);
    if (!s) return;
    for (i = 0; i < 32; i++) {
        uint32_t c = i == 0 || i > BRAND_PENS ? sky[0] : pal[i - 1];
        if (new_enough) SetRGB32(&s->ViewPort, i, (c >> 16 & 255) * 0x01010101UL, (c >> 8 & 255) * 0x01010101UL, (c & 255) * 0x01010101UL);
        else SetRGB4(&s->ViewPort, i, c >> 20 & 15, c >> 12 & 15, c >> 4 & 15);
    }
    brand_draw(s->RastPort.BitMap, (h - BRAND_LINES) / 2, runs);
    cop = AllocMem(sizeof(*cop), MEMF_PUBLIC | MEMF_CLEAR);
    if (cop) {
        CINIT(cop, h * (fine ? 5 : 2) + 4);
        if (cop->FirstCopList) {
            uint32_t last = 0xffffffff;
            for (y = 0; y < h; y++) {
                uint32_t c = sky[y * BRAND_LINES / h];
                if (!fine) c &= 0xf0f0f0;
                if (c == last) continue;
                last = c; CWAIT(cop, y, 0);
                CMOVE(cop, custom.color[0], (UWORD)((c >> 12 & 0xf00) | (c >> 8 & 0xf0) | (c >> 4 & 15)));
                if (fine) {                      /* the low half of an AGA colour goes through LOCT */
                    CMOVE(cop, custom.bplcon3, 0x0e00);
                    CMOVE(cop, custom.color[0], (UWORD)((c >> 8 & 0xf00) | (c >> 4 & 0xf0) | (c & 15)));
                    CMOVE(cop, custom.bplcon3, 0x0c00);
                }
            }
            CEND(cop);
            Forbid(); s->ViewPort.UCopIns = cop; Permit(); /* CloseScreen frees it with the ViewPort */
            VideoControl(s->ViewPort.ColorMap, clip); RethinkDisplay();
        } else FreeMem(cop, sizeof(*cop));
    }
    brand_wait(s);
    native_close(s);
}
#endif
