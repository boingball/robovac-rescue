/* A screen on the Amiga's own chips, whatever a screen promoter says.
 *
 * The game draws straight into bitplanes, so a screen that a promoter
 * (ModePro and the like) has moved to a graphics card shows rubbish, and
 * drawing on it writes over memory that isn't the game's. So: look at the
 * screen that really opened. If it is on a card, close it and ask again
 * with a bitmap of our own in chip memory, which promoters leave alone.
 * If even that is moved, give up and say why. */
#ifndef NATIVE_SCREEN_H
#define NATIVE_SCREEN_H
#include <exec/memory.h>
#include <graphics/displayinfo.h>
#include <graphics/gfxbase.h>
#include <graphics/modeid.h>
#include <graphics/view.h>
#include <intuition/screens.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

static struct BitMap *native_bitmap; /* the open screen's, when it is ours */
static int native_refused;           /* a promoter moved both tries */

static int native_on_card(struct Screen *s)
{
    struct DisplayInfo info;
    ULONG id = GetVPModeID(&s->ViewPort);

    if (GfxBase->LibNode.lib_Version >= 39 &&
        !(GetBitMapAttr(s->RastPort.BitMap, BMA_FLAGS) & BMF_STANDARD)) return 1;
    if (id == (ULONG)INVALID_ID) return 0;
    if (GetDisplayInfoData(NULL, (UBYTE *)&info, sizeof(info), DTAG_DISP, id) &&
        (info.PropertyFlags & DIPF_IS_FOREIGN)) return 1;
    return (id & MONITOR_ID_MASK) > DBLPAL_MONITOR_ID;
}

/* OpenScreenTagList for a screen of this size; close it with native_close. */
static struct Screen *native_open(struct TagItem *tags, ULONG width, ULONG height, ULONG depth)
{
    struct TagItem own[2];
    struct Screen *s;

    if (native_refused) return NULL;
    s = OpenScreenTagList(NULL, tags);
    if (!s || !native_on_card(s)) return s;
    CloseScreen(s);
    if (GfxBase->LibNode.lib_Version < 39) { native_refused = 1; return NULL; }
    native_bitmap = AllocBitMap(width, height, depth, BMF_DISPLAYABLE | BMF_CLEAR, NULL);
    if (!native_bitmap) return NULL;
    own[0].ti_Tag = SA_BitMap; own[0].ti_Data = (ULONG)native_bitmap;
    own[1].ti_Tag = TAG_MORE;  own[1].ti_Data = (ULONG)tags;
    s = OpenScreenTagList(NULL, own);
    if (s && native_on_card(s)) { CloseScreen(s); s = NULL; native_refused = 1; }
    if (!s) { FreeBitMap(native_bitmap); native_bitmap = NULL; }
    return s;
}

static void native_close(struct Screen *s)
{
    CloseScreen(s);
    if (native_bitmap) { WaitBlit(); FreeBitMap(native_bitmap); native_bitmap = NULL; }
}

/* After a failed start: if a promoter was the reason, tell the player. */
static void native_explain(const char *game)
{
    struct EasyStruct es;

    if (!native_refused) return;
    es.es_StructSize = sizeof(es);
    es.es_Flags = 0;
    es.es_Title = (UBYTE *)game;
    es.es_TextFormat = (UBYTE *)"%s\n\n"
                                "This game needs the Amiga's own screen, but it\n"
                                "was moved to the graphics card. Please tell your\n"
                                "screen promoter to leave this game alone.";
    es.es_GadgetFormat = (UBYTE *)"OK";
    EasyRequest(NULL, &es, NULL, (ULONG)game);
}
#endif
