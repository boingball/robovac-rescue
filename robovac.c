#include "robovac.h"
#include <exec/interrupts.h>
#include <hardware/intbits.h>
#include "ilbm.c"
#include "native_screen.h"
#include "brand_show.h"
/* The game draws with the blitter: its pictures are always in the Amiga's
 * own planes, whatever the screen is on. */
#define PICTURE_FRIEND (scr && !card.screen ? scr->RastPort.BitMap : NULL)

#include "game.c"
#include "ai.c"
#include "render.c"
#include "audio.c"
#include "minigames.c"
#include "network.c"


static BOOL HandleAiDifficultyMenuRawKey(UWORD code, BOOL keyUpEvent)
{
    if (!aiDifficultyMenuOpen) return FALSE;
    if (keyUpEvent) return TRUE;

    if (code == RAW_Q || code == RAW_ESC) {
        CloseAiDifficultyMenu();
        return TRUE;
    }
    if (code == RAW_UP) {
        aiDifficultyMenuSelection = (aiDifficultyMenuSelection + 2) % 3;
        return TRUE;
    }
    if (code == RAW_DOWN) {
        aiDifficultyMenuSelection = (aiDifficultyMenuSelection + 1) % 3;
        return TRUE;
    }
    if (code == RAW_1 || code == RAW_E) {
        aiDifficultyMenuSelection = 0;
        ActivateAiDifficultyMenu();
        return TRUE;
    }
    if (code == RAW_2 || code == RAW_N) {
        aiDifficultyMenuSelection = 1;
        ActivateAiDifficultyMenu();
        return TRUE;
    }
    if (code == RAW_3 || code == RAW_H) {
        aiDifficultyMenuSelection = 2;
        ActivateAiDifficultyMenu();
        return TRUE;
    }
    if (code == RAW_RETURN || code == RAW_SPACE) {
        ActivateAiDifficultyMenu();
        return TRUE;
    }

    return TRUE;
}


static BOOL HandleAiSelectMenuRawKey(UWORD code, BOOL keyUpEvent)
{
    if (!aiSelectMenuOpen) return FALSE;
    if (keyUpEvent) return TRUE;

    if (code == RAW_Q || code == RAW_ESC) {
        CloseAiSelectMenu();
        return TRUE;
    }
    if (code == RAW_UP) {
        aiSelectMenuSelection = (aiSelectMenuSelection + 3) & 3;
        return TRUE;
    }
    if (code == RAW_DOWN) {
        aiSelectMenuSelection = (aiSelectMenuSelection + 1) & 3;
        return TRUE;
    }
    if (code == RAW_0 || code == RAW_1 || code == RAW_2 || code == RAW_3) {
        aiSelectMenuSelection = (code == RAW_0) ? 0 : (WORD)code;
        ActivateAiSelectMenu();
        return TRUE;
    }
    if (code == RAW_RETURN || code == RAW_SPACE) {
        ActivateAiSelectMenu();
        return TRUE;
    }

    return TRUE;
}


static BOOL HandlePauseMenuRawKey(UWORD code, BOOL keyUpEvent)
{
    if (!pauseMenuOpen) return FALSE;
    if (keyUpEvent) return TRUE;

    if (code == RAW_Q || code == RAW_ESC) {
        ClosePauseMenu();
        return TRUE;
    }
    if (code == RAW_UP || code == RAW_DOWN) {
        pauseMenuSelection = 1 - pauseMenuSelection;
        return TRUE;
    }
    if (code == RAW_RETURN || code == RAW_SPACE) {
        ActivatePauseMenuSelection();
        return TRUE;
    }

    return TRUE;
}



static BOOL ActivateSpaceOrFireAction(void)
{
    if (gameState == GAME_ROUND_END) {
        if (ShouldStartMiniGameAfterRound(roundIndex)) StartMiniGameIntro();
        else { roundIndex++; MarkHudStatusTextDirty(); ResetLevel(); }
        return TRUE;
    }
    if (gameState == GAME_MINIGAME_INTRO) { RestartCurrentMiniGame(); return TRUE; }
    if (gameState == GAME_MINIGAME_END) {
        roundIndex++;
        MarkHudStatusTextDirty();
        if (partyModeActive) {
            if (partyModeQueueIndex >= MINIGAME_COUNT) FinalizeMatchEnd();
            else StartMiniGameIntro();
        } else {
            ResetLevel();
        }
        return TRUE;
    }
    if (gameState == GAME_MATCH_END && bonusAvailable) { StartBonusRound(); return TRUE; }
    if (gameState == GAME_BONUS_END || gameState == GAME_MATCH_END) { EnterTitleScreen(); return TRUE; }
    if (gameState == GAME_TITLE && titleTwoPlayerArmed && !titlePlayer2Locked) { TitleLockPlayer2(); return TRUE; }
    /* Solo confirms land here too, not just the two-player flow: previously
     * this skipped straight to the difficulty popup using whatever aiRivals
     * happened to be left over (default 1), so a joystick-only player who
     * had no way to type "1"/"2"/"3"/"O" first could never actually choose
     * a rival count - they always got 1 AI. Show the same "how many rivals"
     * popup two-player mode gets instead. */
    if (gameState == GAME_TITLE) { OpenAiSelectMenu(aiRivals); return TRUE; }
    return FALSE;
}


static void HandleRawKey(UWORD rawCode)
{
    BOOL keyUpEvent = (rawCode & 0x80) ? TRUE : FALSE;
    UWORD code = rawCode & 0x7F;

    /* Attract mode: any keypress hands control straight back to a real
     * player instead of being interpreted as a P1/P2 command. */
    if (demoModeActive) {
        if (!keyUpEvent) {
            demoModeActive = FALSE;
            EnterTitleScreen();
        }
        return;
    }

    if (HandleAiDifficultyMenuRawKey(code, keyUpEvent)) {
        return;
    }

    if (HandleAiSelectMenuRawKey(code, keyUpEvent)) {
        return;
    }

    if (HandlePauseMenuRawKey(code, keyUpEvent)) {
        return;
    }

    if (code == RAW_ESC && !keyUpEvent) {
        running = FALSE;
        return;
    }

    if (!keyUpEvent && code == RAW_Q && IsArenaPlaying()) {
        OpenPauseMenu();
        return;
    }

    /* Hidden Big Head mode: a purely cosmetic toggle, works any time during
     * play. `B` was already taken by Player 1's fire, so this rides `G`. */
    if (!keyUpEvent && code == RAW_G) {
        bigHeadMode = !bigHeadMode;
        if (IsArenaPlaying()) {
            ForceGameplayFullPresent();
            snprintf(lastPowerText, sizeof(lastPowerText), "BIG MODE %s", bigHeadMode ? "ON" : "OFF");
            lastPowerTicks = 80;
        }
        return;
    }

    if (!keyUpEvent && gameState == GAME_INTRO) {
        EnterTitleScreen();
        return;
    }

    if (!keyUpEvent && gameState == GAME_TITLE) {
        if (code == RAW_LEFT) { if (!titleTwoPlayerArmed || titlePlayer2Locked) { titleSelectPlayer = 0; MarkTitlePanelDirty(); TitleChooseVariant(0, -1); } return; }
        if (code == RAW_RIGHT) { if (!titleTwoPlayerArmed || titlePlayer2Locked) { titleSelectPlayer = 0; MarkTitlePanelDirty(); TitleChooseVariant(0, 1); } return; }
        if (code == RAW_Z) { if (!titleTwoPlayerArmed || titlePlayer2Locked) TitleArmTwoPlayer(); titleSelectPlayer = 1; MarkTitlePanelDirty(); TitleChooseVariant(1, -1); return; }
        if (code == RAW_C) { if (!titleTwoPlayerArmed || titlePlayer2Locked) TitleArmTwoPlayer(); titleSelectPlayer = 1; MarkTitlePanelDirty(); TitleChooseVariant(1, 1); return; }
        if (code == RAW_V || code == RAW_LALT || code == RAW_LSHIFT || code == RAW_CTRL) { TitlePlayer2Fire(); return; }
        /* Don't hijack the title screen into a demo while the AI
         * difficulty/rival menus are up mid-selection - starting a match
         * pulls the rug out from under whatever the player was choosing
         * and can leave that menu's cached overlay stuck on screen. */
        if (code == RAW_D && !aiDifficultyMenuOpen && !aiSelectMenuOpen) { StartHooverMode(); return; }
        if (code == RAW_P && !aiDifficultyMenuOpen && !aiSelectMenuOpen) { StartPartyMode(); return; }
        if (code == RAW_0 && titleTwoPlayerArmed && titlePlayer2Locked) { OpenAiSelectMenu(0); return; }
        if (code == RAW_1) { StartWithRivals(1); return; }
        if (code == RAW_2) { StartWithRivals(2); return; }
        if (code == RAW_3) { StartWithRivals(3); return; }
        if (code == RAW_4) { CycleGameSpeed(); return; }
        if (code == RAW_O) { StartWithRivals(9); return; }
        if (code == RAW_E) { maxBattery = 110; batteryCostPerMove = 1; MarkHudStatusTextDirty(); return; }
        if (code == RAW_S) { maxBattery = 55; batteryCostPerMove = 2; MarkHudStatusTextDirty(); return; }
        if (code == RAW_H) { maxBattery = 36; batteryCostPerMove = 3; MarkHudStatusTextDirty(); return; }
    }

    if (!keyUpEvent && (code == RAW_B || code == RAW_RALT || code == RAW_RSHIFT)) { FirePlayerBolt(0); return; }
    if (!keyUpEvent && (code == RAW_V || code == RAW_LALT || code == RAW_LSHIFT || code == RAW_CTRL)) {
        FirePlayerBolt(1);
        return;
    }

    if (!keyUpEvent && code == RAW_R) {
        if (gameState == GAME_PLAYING) { ResetLevel(); return; }
        if (gameState == GAME_BONUS_PLAYING) { StartBonusRound(); return; }
        if (gameState == GAME_MINIGAME_PLAYING) { RestartCurrentMiniGame(); return; }
    }

    if (!keyUpEvent && (code == RAW_SPACE || code == RAW_RETURN)) {
        if (ActivateSpaceOrFireAction()) return;
        /* Nothing to confirm: Space is player 1's fire, as the joystick's
         * button is (B still fires too). FirePlayerBolt ignores it outside
         * play and the mini-games that use the bolt. */
        if (code == RAW_SPACE) { FirePlayerBolt(0); return; }
    }

    switch (code) {
        case RAW_LEFT:  keyLeft[0]  = !keyUpEvent; break;
        case RAW_RIGHT: keyRight[0] = !keyUpEvent; break;
        case RAW_UP:    keyUp[0]    = !keyUpEvent; break;
        case RAW_DOWN:  keyDown[0]  = !keyUpEvent; break;
        case RAW_Z:     keyLeft[1]  = !keyUpEvent; break;
        case RAW_C:     keyRight[1] = !keyUpEvent; break;
        case RAW_S:     keyUp[1]    = !keyUpEvent; break;
        case RAW_X:     keyDown[1]  = !keyUpEvent; break;
        /* D: down as well, in another matrix row from Z and C (X shares
         * theirs), so the low diagonals arrive on an A1200 keyboard */
        case RAW_D:     keyDown[1]  = !keyUpEvent; break;
        default: break;
    }
}

static BOOL ReadJoystickFire(WORD id)
{
    UBYTE pra = ciaa.ciapra;

    /* On-screen J1/P1 deliberately uses the physical Amiga joystick port
     * (custom.joy1dat plus CIAA PRA bit 7).  On-screen J2/P2 uses the mouse
     * port (custom.joy0dat plus CIAA PRA bit 6), with fire-only protection
     * applied in PollJoysticks outside the title join/confirm flow.
     */
    if (id == 0) return (pra & 0x80) ? FALSE : TRUE;
    return (pra & 0x40) ? FALSE : TRUE;
}


static void ResetJoystickConfirmHold(WORD id)
{
    if (id < 0 || id >= MAX_HUMAN_PLAYERS) return;
    joyFireHoldTicks[id] = 0;
    joyFireHoldTriggered[id] = FALSE;
    joyBluePrev[id] = FALSE;
}


static void ResetAllJoystickConfirmHolds(void)
{
    WORD i;
    for (i = 0; i < MAX_HUMAN_PLAYERS; i++) {
        ResetJoystickConfirmHold(i);
    }
}


static BOOL ReadJoystickBlueButton(WORD id)
{
    /* The second fire button (a CD32 pad's blue button, or a two-button
     * stick's second button) is wired to the port's POTY pin, not the CIA
     * fire line.  PollJoysticks drives the pot data lines high via POTGO each
     * frame; a pressed second button then grounds its POTY line, so the
     * matching POTINP data bit reads back low:
     *   Player 1 (joystick port, id 0): POTY = POTINP bit 14 (DATRY)
     *   Player 2 (mouse port,   id 1): POTY = POTINP bit 10 (DATLY)
     * This reads the CD32 blue button in the pad's default (un-shifted) mode
     * without the full CD32 shift-register protocol the other pad buttons
     * would need.  Hold-to-confirm stays as a fallback for one-button sticks.
     */
    UWORD pin = custom.potinp;
    if (id == 0) return (pin & 0x4000) ? FALSE : TRUE;
    return (pin & 0x0400) ? FALSE : TRUE;
}


static BOOL UpdateJoystickConfirmHold(WORD id, BOOL fire)
{
    if (id < 0 || id >= MAX_HUMAN_PLAYERS) return FALSE;

    if (!fire) {
        joyFireHoldTicks[id] = 0;
        joyFireHoldTriggered[id] = FALSE;
        return FALSE;
    }

    if (joyFireHoldTriggered[id]) return FALSE;
    if (joyFireHoldTicks[id] < JOY_CONFIRM_HOLD_FRAMES) joyFireHoldTicks[id]++;
    if (joyFireHoldTicks[id] >= JOY_CONFIRM_HOLD_FRAMES) {
        joyFireHoldTriggered[id] = TRUE;
        return TRUE;
    }
    return FALSE;
}


static BOOL ActivateTitleJoystickConfirmAction(void)
{
    if (aiDifficultyMenuOpen) { ActivateAiDifficultyMenu(); return TRUE; }
    if (aiSelectMenuOpen) { ActivateAiSelectMenu(); return TRUE; }
    return ActivateSpaceOrFireAction();
}


static void HandleAiDifficultyJoystick(BOOL up, BOOL down, BOOL firePressed)
{
    static BOOL prevUp = FALSE;
    static BOOL prevDown = FALSE;

    if (!aiDifficultyMenuOpen) {
        prevUp = up;
        prevDown = down;
        return;
    }

    if (up && !prevUp) {
        aiDifficultyMenuSelection = (aiDifficultyMenuSelection + 2) % 3;
    }
    if (down && !prevDown) {
        aiDifficultyMenuSelection = (aiDifficultyMenuSelection + 1) % 3;
    }
    if (firePressed) {
        ActivateAiDifficultyMenu();
    }

    prevUp = up;
    prevDown = down;
}


static void HandleAiSelectJoystick(BOOL up, BOOL down, BOOL firePressed)
{
    static BOOL prevUp = FALSE;
    static BOOL prevDown = FALSE;

    if (!aiSelectMenuOpen) {
        prevUp = up;
        prevDown = down;
        return;
    }

    if (up && !prevUp) {
        aiSelectMenuSelection = (aiSelectMenuSelection + 3) & 3;
    }
    if (down && !prevDown) {
        aiSelectMenuSelection = (aiSelectMenuSelection + 1) & 3;
    }
    if (firePressed) {
        ActivateAiSelectMenu();
    }

    prevUp = up;
    prevDown = down;
}


static void HandleTitleJoystick(WORD id, BOOL left, BOOL right, BOOL up, BOOL down, BOOL firePressed, BOOL confirmPressed)
{
    static BOOL prevLeft[MAX_HUMAN_PLAYERS] = {FALSE, FALSE};
    static BOOL prevRight[MAX_HUMAN_PLAYERS] = {FALSE, FALSE};

    if (gameState != GAME_TITLE) {
        prevLeft[id] = left;
        prevRight[id] = right;
        if (id == 0) {
            HandleAiSelectJoystick(FALSE, FALSE, FALSE);
            HandleAiDifficultyJoystick(FALSE, FALSE, FALSE);
        }
        return;
    }

    if (!joyEnabled[id]) {
        prevLeft[id] = left;
        prevRight[id] = right;
        if (id == 0) {
            HandleAiSelectJoystick(FALSE, FALSE, FALSE);
            HandleAiDifficultyJoystick(FALSE, FALSE, FALSE);
        }
        return;
    }

    if (aiDifficultyMenuOpen) {
        if (id == 0) {
            /* A plain fire tap selects the highlighted entry here too, not
             * just blue/hold-to-confirm, so a single-fire-button stick or an
             * undetected CD32 pad can still drive this menu. */
            HandleAiDifficultyJoystick(up, down, confirmPressed || firePressed);
        }
        prevLeft[id] = left;
        prevRight[id] = right;
        return;
    }

    if (aiSelectMenuOpen) {
        if (id == 0) {
            HandleAiSelectJoystick(up, down, confirmPressed || firePressed);
        }
        prevLeft[id] = left;
        prevRight[id] = right;
        return;
    }

    if (confirmPressed) {
        ActivateTitleJoystickConfirmAction();
        prevLeft[id] = left;
        prevRight[id] = right;
        return;
    }

    if (firePressed) {
        if (id == 0) {
            /* J1 fire shares the left mouse button line, so on the title
             * screen it only confirms/focuses Player 1's carousel selection.
             * Starting/advancing is left to Space, keyboard AI shortcuts, or
             * the J1 second button/RMB path handled by Intuition.
             */
            titleSelectPlayer = 0;
            MarkTitlePanelDirty();
        } else if (id == 1) {
            TitleArmTwoPlayer();
        }
        prevLeft[id] = left;
        prevRight[id] = right;
        return;
    }

    if (id == 0) {
        if (!titleTwoPlayerArmed || titlePlayer2Locked) {
            titleSelectPlayer = 0;
            MarkTitlePanelDirty();
            if (left && !prevLeft[id]) TitleChooseVariant(0, -1);
            if (right && !prevRight[id]) TitleChooseVariant(0, 1);
        }
    } else if (titleTwoPlayerArmed && !titlePlayer2Locked) {
        titleSelectPlayer = 1;
        MarkTitlePanelDirty();
        if (left && !prevLeft[id]) TitleChooseVariant(1, -1);
        if (right && !prevRight[id]) TitleChooseVariant(1, 1);
    }

    prevLeft[id] = left;
    prevRight[id] = right;
}


static void PollJoysticks(void)
{
    UWORD dat[MAX_HUMAN_PLAYERS];
    WORD i;

    /* CD32 pads were previously read through lowlevel.library's ReadJoyPort()
     * to expose all seven buttons via its shift-register protocol. That call
     * ran every single frame right before the direct joy1dat/CIA reads below,
     * and on real hardware left P1's port completely unresponsive (movement
     * and fire both dead) -- almost certainly the two fighting over the same
     * POTGO/shift-register lines. A CD32 pad's d-pad and red fire button are
     * already wired to the standard joystick lines for compatibility, and its
     * blue button already reads through the POTY pin trick in
     * ReadJoystickBlueButton below, so dropping the lowlevel path only costs
     * the pad's Play button (Q still pauses from the keyboard) in exchange
     * for the port actually working. */

    /* Drive the four pot data lines high as outputs so the second-button
     * (two-button stick button 2) read in ReadJoystickBlueButton is valid this
     * frame; a pressed button then pulls its POTY line low. */
    custom.potgo = 0xff00;

    dat[0] = custom.joy1dat; /* on-screen J1/P1 = physical joystick port */
    dat[1] = custom.joy0dat; /* on-screen J2/P2 = mouse port */

    for (i = 0; i < MAX_HUMAN_PLAYERS; i++) {
        WORD stateBefore = gameState;
        BOOL left, right, up, down, fire, blue;
        BOOL bluePressed;
        BOOL directionActive;
        BOOL firePressed;
        BOOL holdConfirmed;
        BOOL confirmPressed;

        left  = JOY_LEFT(dat[i]);
        right = JOY_RIGHT(dat[i]);
        up    = JOY_UP(dat[i]);
        down  = JOY_DOWN(dat[i]);
        fire  = ReadJoystickFire(i);
        blue  = ReadJoystickBlueButton(i);

        directionActive = left || right || up || down;

        /* Outside the title screen, keep mouse-port protection for the direct
         * read: a mouse left click is electrically the same as J2/P2 fire.
         * During the title screen, allow fire-only input so player 2 can
         * join/arm before moving the stick and so hold-to-confirm works. The
         * intro screen gets the same exemption so a P2 joystick's fire button
         * can skip it (a stray mouse click there already skips the intro too,
         * via the SELECTDOWN handler in PollWindowMessages).
         */
        if (gameState != GAME_TITLE && gameState != GAME_INTRO && i == 1 && !joyEnabled[i] && !directionActive) {
            fire = FALSE;
        }

        bluePressed = (blue && !joyBluePrev[i]) ? TRUE : FALSE;

        if (gameState == GAME_TITLE && (directionActive || fire || blue)) titleIdleTicks = 0;

        if (gameState == GAME_INTRO) {
            if (fire || blue) {
                joyFirePrev[i] = fire;
                joyBluePrev[i] = blue;
                EnterTitleScreen();
                return;
            }
            joyFirePrev[i] = fire;
            joyBluePrev[i] = blue;
            continue;
        }

        if (pauseMenuOpen) {
            BOOL upEdge = up && !pauseJoyUpPrev[i];
            BOOL downEdge = down && !pauseJoyDownPrev[i];
            BOOL fireEdge = fire && !joyFirePrev[i];

            pauseJoyUpPrev[i] = up;
            pauseJoyDownPrev[i] = down;
            joyFirePrev[i] = fire;
            joyBluePrev[i] = blue;

            if (upEdge || downEdge) {
                pauseMenuSelection = 1 - pauseMenuSelection;
            }
            if (fireEdge || bluePressed) {
                ActivatePauseMenuSelection();
            }
            continue;
        }

        if (demoModeActive) {
            BOOL newDemoInput;

            if (!demoJoyPrimed) {
                demoPrevLeft[i] = left;
                demoPrevRight[i] = right;
                demoPrevUp[i] = up;
                demoPrevDown[i] = down;
                demoPrevFire[i] = fire;
                demoPrevBlue[i] = blue;
                joyFirePrev[i] = fire;
                joyBluePrev[i] = blue;
                if (i == MAX_HUMAN_PLAYERS - 1) demoJoyPrimed = TRUE;
                continue;
            }

            newDemoInput = (left && !demoPrevLeft[i]) ||
                           (right && !demoPrevRight[i]) ||
                           (up && !demoPrevUp[i]) ||
                           (down && !demoPrevDown[i]) ||
                           (fire && !demoPrevFire[i]) ||
                           (blue && !demoPrevBlue[i]);

            demoPrevLeft[i] = left;
            demoPrevRight[i] = right;
            demoPrevUp[i] = up;
            demoPrevDown[i] = down;
            demoPrevFire[i] = fire;
            demoPrevBlue[i] = blue;

            if (newDemoInput) {
                demoModeActive = FALSE;
                joyFirePrev[i] = fire;
                joyBluePrev[i] = blue;
                EnterTitleScreen();
                return;
            }
        }

        firePressed = (fire && !joyFirePrev[i]) ? TRUE : FALSE;
        if (gameState == GAME_TITLE) {
            holdConfirmed = UpdateJoystickConfirmHold(i, fire);
            confirmPressed = bluePressed || holdConfirmed;
        } else {
            ResetJoystickConfirmHold(i);
            holdConfirmed = FALSE;
            confirmPressed = FALSE;
        }

        if (firePressed || (gameState == GAME_TITLE && fire)) {
            if (!joyEnabled[i] && gameState == GAME_TITLE) MarkTitleAllDirty();
            joyEnabled[i] = TRUE;
        }

        if (gameState == GAME_TITLE) {
            HandleTitleJoystick(i, left, right, up, down, firePressed, confirmPressed);
        }

        joyLeft[i] = joyEnabled[i] ? left : FALSE;
        joyRight[i] = joyEnabled[i] ? right : FALSE;
        joyUp[i] = joyEnabled[i] ? up : FALSE;
        joyDown[i] = joyEnabled[i] ? down : FALSE;

        if (stateBefore == GAME_PLAYING || stateBefore == GAME_BONUS_PLAYING ||
            stateBefore == GAME_MINIGAME_PLAYING) {
            if (joyEnabled[i] && firePressed) FirePlayerBolt(i);
        } else if (stateBefore != GAME_TITLE && joyEnabled[i] && firePressed) {
            ActivateSpaceOrFireAction();
        }
        joyFirePrev[i] = fire;
        joyBluePrev[i] = blue;
    }
}


static void PollWindowMessages(void)
{
    struct IntuiMessage *msg;

    if (!win || !win->UserPort) return;

    while ((msg = (struct IntuiMessage *)GetMsg(win->UserPort))) {
        ULONG cls = msg->Class;
        UWORD code = msg->Code;

        ReplyMsg((struct Message *)msg);

        if (gameState == GAME_TITLE) titleIdleTicks = 0;

        if (cls == IDCMP_RAWKEY) {
            HandleRawKey(code);
        } else if (cls == IDCMP_MOUSEBUTTONS) {
            if (demoModeActive && code == SELECTDOWN) {
                demoModeActive = FALSE;
                EnterTitleScreen();
                continue;
            }
            if (code == SELECTDOWN && gameState == GAME_INTRO) EnterTitleScreen();
            if (code == MENUDOWN && !IsArenaPlaying()) {
                if (aiDifficultyMenuOpen) ActivateAiDifficultyMenu();
                else if (aiSelectMenuOpen) ActivateAiSelectMenu();
                else ActivateSpaceOrFireAction();
            }
            /* J1 fire shares the left mouse button line on Amiga hardware, so
             * title-screen SELECTDOWN must not start/activate menus.  Let
             * PollJoysticks consume the fire press and enable J1 instead.
             * J1 second fire/RMB arrives as MENUDOWN and can start/advance.
             */
        }
    }
}


static void DrainWindowMessages(void)
{
    struct IntuiMessage *msg;

    if (!win || !win->UserPort) return;

    while ((msg = (struct IntuiMessage *)GetMsg(win->UserPort))) {
        ReplyMsg((struct Message *)msg);
    }
}


/* -------------------------------------------------------------------------
 * Version and options
 * ------------------------------------------------------------------------- */

static const char versionTag[] __attribute__((used)) = "$VER: RoboVac Rescue 1.1 (29.12.2026)";

/* The screen's refresh: 50 on a PAL screen, 60 on NTSC. The game's timing
 * (movement, timers, countdowns) is counted in PAL frames, so on a 60 Hz
 * screen one frame in six leaves the game where it was. */
static WORD displayHz = 50;

static BOOL WordIs(const char *word, const char *name)
{
    while (*name) {
        char a = *word++, b = *name++;
        if (a >= 'a' && a <= 'z') a = (char)(a - 32);
        if (a != b) return FALSE;
    }
    return *word == '\0';
}

/* One option word, from the Shell or a ToolType: SPEED=LOW|NORMAL|HIGH,
 * BATTERY=EASY|NORMAL|HARD, BIGHEAD, NATIVE, RTG, NOBRAND. Anything else (a ToolType in
 * brackets, switched off) is ignored. */
static BOOL showBrand = TRUE;
static void ApplyOption(const char *word)
{
    if (!word) return;
    if (WordIs(word, "SPEED=LOW")) gameSpeed = GAME_SPEED_LOW;
    else if (WordIs(word, "SPEED=NORMAL")) gameSpeed = GAME_SPEED_NORMAL;
    else if (WordIs(word, "SPEED=HIGH")) gameSpeed = GAME_SPEED_HIGH;
    else if (WordIs(word, "BATTERY=EASY")) { maxBattery = 110; batteryCostPerMove = 1; }
    else if (WordIs(word, "BATTERY=NORMAL")) { maxBattery = 55; batteryCostPerMove = 2; }
    else if (WordIs(word, "BATTERY=HARD")) { maxBattery = 36; batteryCostPerMove = 3; }
    else if (WordIs(word, "BIGHEAD")) bigHeadMode = TRUE;
    else if (WordIs(word, "NOBRAND")) showBrand = FALSE;
    else card_option(word);             /* NATIVE or RTG */
}

extern struct WBStartup *_WBenchMsg;
struct Library *IconBase;

/* The options: the Shell's arguments, or started from Workbench, the icon's
 * ToolTypes (icon.library is opened only then, and only for this). */
static void ReadOptions(int argc, char **argv)
{
    struct DiskObject *icon;
    struct WBArg *arg;
    BPTR old;
    int i;

    if (argc > 0) {
        for (i = 1; i < argc; i++) ApplyOption(argv[i]);
        return;
    }
    if (!_WBenchMsg || _WBenchMsg->sm_NumArgs < 1) return;
    IconBase = OpenLibrary("icon.library", 36);
    if (!IconBase) return;
    arg = _WBenchMsg->sm_ArgList;
    old = CurrentDir(arg->wa_Lock);
    icon = GetDiskObject(arg->wa_Name);
    CurrentDir(old);
    if (icon) {
        char **tt;
        for (tt = (char **)icon->do_ToolTypes; tt && *tt; tt++) ApplyOption(*tt);
        FreeDiskObject(icon);
    }
    CloseLibrary(IconBase);
    IconBase = NULL;
}


/* -------------------------------------------------------------------------
 * Screen/window setup
 * ------------------------------------------------------------------------- */

static void CloseScreenOf(struct Screen *s)
{
    if (card.screen) card_close();
    else native_close(s);
}

/* The boingball.uk screen: its picture is only in memory while it shows. */
static void ShowBrand(void)
{
    BPTR fh;
    LONG size;
    UBYTE *all;

    if (!showBrand || !(fh = Open((STRPTR)"PROGDIR:tiles/boingball.dat", MODE_OLDFILE))) return;
    Seek(fh, 0, OFFSET_END);
    size = Seek(fh, 0, OFFSET_BEGINNING);
    all = size > (BRAND_PENS + BRAND_LINES) * 4 ? AllocMem(size, MEMF_ANY) : NULL;
    if (all) {
        const uint32_t *pal = (const uint32_t *)all;
        if (Read(fh, all, size) == size)
            brand_show("RoboVac Rescue", pal, pal + BRAND_PENS, (const uint8_t *)(pal + BRAND_PENS + BRAND_LINES));
        FreeMem(all, size);
    }
    Close(fh);
}

static BOOL OpenGameScreen(void)
{
    /* The game is 320 x 256: ask for PAL low-res by name when there is one
     * (an NTSC Amiga's own screens show 200 lines; on an ECS or AGA machine
     * with the PAL monitor it can still have all 256), otherwise the
     * machine's own low-res. Always name a mode: with none, a screen
     * promoter sees $FFFFFFFF and may move the game to a graphics card. */
    struct TagItem tags[] = {
        { SA_DisplayID, LORES_KEY },
        { SA_Width,     SCREEN_W },
        { SA_Height,    SCREEN_H },
        { SA_Depth,     DEPTH },
        { SA_Type,      CUSTOMSCREEN },
        { SA_Title,     (ULONG)"RoboVac Rescue" },
        { SA_ShowTitle, FALSE },
        { TAG_END, 0 }
    };
    if (ModeNotAvailable(PAL_MONITOR_ID | LORES_KEY) == 0)
        tags[0].ti_Data = PAL_MONITOR_ID | LORES_KEY;

    if (card_wanted()) scr = card_open(SCREEN_W, SCREEN_H, "RoboVac Rescue");
    if (!scr) scr = native_open(tags, SCREEN_W, SCREEN_H, DEPTH);

    if (!scr) {
        printf("Could not open custom screen\n");
        native_explain("RoboVac Rescue");
        return FALSE;
    }

    {
        ULONG monitor = GetVPModeID(&scr->ViewPort) & MONITOR_ID_MASK;
        BOOL pal = card.screen ? (GfxBase->DisplayFlags & PAL) != 0 : monitor == PAL_MONITOR_ID ||
                   (monitor == DEFAULT_MONITOR_ID && (GfxBase->DisplayFlags & PAL));
        displayHz = pal ? 50 : 60;
        if (!pal) printf("NTSC screen: 60 Hz, the game kept to PAL time; the bottom 56 lines may be out of sight\n");
    }

    LoadRGB4(&scr->ViewPort, palette, 32);

    /* Building the robots' frames takes a while on a 68000: say so, rather
     * than leave a black screen. */
    SetAPen(&scr->RastPort, 13);
    SetDrMd(&scr->RastPort, JAM1);
    Move(&scr->RastPort, (scr->Width - 10 * 8) / 2, scr->Height / 2);
    Text(&scr->RastPort, "LOADING...", 10);

    InitTitleEffectQuality();

    audioSilenceWord = (UWORD *)AllocMem(sizeof(UWORD), MEMF_CHIP | MEMF_PUBLIC | MEMF_CLEAR);
    if (!audioSilenceWord) {
        printf("Could not allocate chip RAM for audio silence guard; one-shot samples may repeat\n");
    }

    renderBM = AllocBitMap(SCREEN_W, SCREEN_H, DEPTH,
                           BMF_CLEAR | BMF_DISPLAYABLE,
                           PICTURE_FRIEND);
    if (!renderBM) {
        printf("Could not allocate render bitmap\n");
        CloseScreenOf(scr);
        scr = NULL;
        return FALSE;
    }

    roomBM = AllocBitMap(SCREEN_W, SCREEN_H, DEPTH,
                         BMF_CLEAR | BMF_DISPLAYABLE,
                         PICTURE_FRIEND);
    if (!roomBM) {
        printf("Could not allocate room bitmap\n");
        FreeBitMap(renderBM);
        renderBM = NULL;
        renderRP.BitMap = NULL;
        CloseScreenOf(scr);
        scr = NULL;
        return FALSE;
    }

    InitRastPort(&renderRP);
    renderRP.BitMap = renderBM;

    InitRastPort(&roomRP);
    roomRP.BitMap = roomBM;

    if (!InitRoundStartOverlayCache()) {
        printf("Round-start overlay cache allocation failed; simple countdown text fallback enabled\n");
    }

    if (!InitTileCache()) {
        FreeRoundStartOverlayCache();
        FreeBitMap(roomBM);
        roomBM = NULL;
        roomRP.BitMap = NULL;
        FreeBitMap(renderBM);
        renderBM = NULL;
        renderRP.BitMap = NULL;
        CloseScreenOf(scr);
        scr = NULL;
        return FALSE;
    }

    if (!InitRobotBobs()) {
        printf("Robot BOB cache allocation failed; fallback drawing enabled\n");
    }

    if (!AllocTitleStaticCache()) {
        printf("Could not reserve title static cache before menu music load; direct title rendering fallback active\n");
    }

    if (!LoadIntroTitleImage()) {
        printf("Optional PROGDIR:tiles/robovac-title.iff not loaded; starting at menu\n");
    }

    /* The game's own sounds first: on a 1 MB Amiga there may be no room
     * left for the menu tune, and the game needs these more. */
    LoadRoundStartSamples();
    LoadGameplaySamples();
    LoadMenuMusicStream();

    win = OpenWindowTags(NULL,
        WA_CustomScreen, (ULONG)scr,
        WA_Left,         0,
        WA_Top,          0,
        WA_Width,        scr->Width,
        WA_Height,       scr->Height,
        WA_Backdrop,     TRUE,
        WA_Borderless,   TRUE,
        WA_Activate,     TRUE,
        WA_RMBTrap,      TRUE,
        WA_IDCMP,        IDCMP_RAWKEY | IDCMP_MOUSEBUTTONS,
        TAG_END);

    if (!win) {
        printf("Could not open game window\n");
        CloseGameScreen();
        return FALSE;
    }

    return TRUE;
}


static void CloseGameScreen(void)
{
    FreeGameplaySamples();
    FreeRoundStartSamples();
    FreeMenuMusicSample();
    FreeTitleCopperGradient();

    if (win) {
        DrainWindowMessages();
        CloseWindow(win);
        win = NULL;
    }

    FreeIntroTitleImage();
    FreeTitleStaticCache();
    FreeTitleCarouselCache();
    FreeBonusBossCache();
    FreeBoltCache();
    FreeRobotScaledCache();
    FreeSpeedTrailCache();
    FreePuckCache();

    if (robotCacheBM) {
        FreeBitMap(robotCacheBM);
        robotCacheBM = NULL;
    }

    if (robotMaskBM) {
        FreeBitMap(robotMaskBM);
        robotMaskBM = NULL;
    }
    robotRP.BitMap = NULL;

    FreeRoundStartOverlayCache();

    if (tileCacheBM) {
        FreeBitMap(tileCacheBM);
        tileCacheBM = NULL;
    }
    tileRP.BitMap = NULL;

    if (roomBM) {
        FreeBitMap(roomBM);
        roomBM = NULL;
    }
    roomRP.BitMap = NULL;

    if (hudBM) {
        FreeBitMap(hudBM);
        hudBM = NULL;
    }

    if (renderBM) {
        FreeBitMap(renderBM);
        renderBM = NULL;
    }
    renderRP.BitMap = NULL;

    if (scr) {
        CloseScreenOf(scr);
        scr = NULL;
    }

    if (audioSilenceWord) {
        FreeMem(audioSilenceWord, sizeof(UWORD));
        audioSilenceWord = NULL;
    }
}


/* Vertical blanks, counted by an interrupt server: how many 50ths of a
 * second each frame took, so the game keeps its speed when a frame takes
 * longer than one (an unexpanded A500 or A1200 in a busy room). */
static volatile ULONG vblankCount = 0;
static struct Interrupt vblankServer;
static BOOL vblankServerAdded = FALSE;

static ULONG VBlankServerCode(void)
{
    vblankCount++;
    return 0;                   /* Z set: let the other servers run too */
}

static void AddVBlankServer(void)
{
    vblankServer.is_Node.ln_Type = NT_INTERRUPT;
    vblankServer.is_Node.ln_Pri = -60;
    vblankServer.is_Node.ln_Name = (char *)"RoboVac Rescue";
    vblankServer.is_Data = NULL;
    vblankServer.is_Code = (void (*)(void))VBlankServerCode;
    AddIntServer(INTB_VERTB, &vblankServer);
    vblankServerAdded = TRUE;
}

static void RemVBlankServer(void)
{
    if (vblankServerAdded) RemIntServer(INTB_VERTB, &vblankServer);
    vblankServerAdded = FALSE;
}

/* Game steps a frame: one per 50th of a second that passed while playing
 * (up to four, beyond which the game slows rather than jumps); one a frame
 * on the menus.  On a 60 Hz screen five steps go to every six frames, so
 * the game keeps to PAL time, as before. */
#define MAX_STEPS_A_FRAME 4

int main(int argc, char **argv)
{
    WORD ntscFrame = 0;
    ULONG lastVblank;
    WORD stepTime = 0;

    printf("RoboVac Rescue 1.1 starting...\n");
    ReadOptions(argc, argv);
    SeedRandom();
    ShowBrand();

    if (!OpenGameScreen()) {
        return 20;
    }

    gameState = introTitleBM ? GAME_INTRO : GAME_TITLE;
    if (gameState == GAME_TITLE) {
        PrepareTitlePresentation();
    }

    AddVBlankServer();
    lastVblank = vblankCount;

    while (running) {
        ULONG nowVblank;
        WORD steps, k;
        PollWindowMessages();
        PollJoysticks();

        if (gameState == GAME_TITLE && !aiDifficultyMenuOpen && !aiSelectMenuOpen) {
            titleIdleTicks++;
            if (titleIdleTicks >= TITLE_IDLE_DEMO_TICKS) {
                titleIdleTicks = 0;
                StartDemoMode();
            }
        } else {
            titleIdleTicks = 0;
        }

        nowVblank = vblankCount;
        if (IsArenaPlaying()) {
            ULONG gone = nowVblank - lastVblank;
            if (gone > MAX_STEPS_A_FRAME + 1) gone = MAX_STEPS_A_FRAME + 1;
            stepTime = (WORD)(stepTime + gone * (displayHz == 60 ? 5 : 6));
            steps = (WORD)(stepTime / 6);
            stepTime = (WORD)(stepTime % 6);
            if (steps > MAX_STEPS_A_FRAME) {
                steps = MAX_STEPS_A_FRAME;
                stepTime = 0;
            }
        } else {
            /* On a 60 Hz screen, one frame in six holds the game still, so
             * it runs at the speed it was made for (counted in PAL frames). */
            steps = (displayHz == 60 && ++ntscFrame >= 6) ? 0 : 1;
            if (!steps) ntscFrame = 0;
            stepTime = 0;
        }
        lastVblank = nowVblank;
        for (k = 0; k < steps; k++) {
            dirtyKeepRects = k > 0 ? TRUE : FALSE;
            dirtyMoreSteps = k < steps - 1 ? TRUE : FALSE;
            StepGame();
            if (!IsArenaPlaying()) break;
        }
        dirtyKeepRects = FALSE;
        dirtyMoreSteps = FALSE;
        if (steps == 0 && IsArenaPlaying()) {
            /* nothing moved: the picture on screen is still right */
            WaitTOF();
            ServiceTitleMusicForState();
            continue;
        }
        DrawFrame();
        WaitTOF();
        PresentFrame();
        ServiceTitleMusicForState();
    }

    RemVBlankServer();

    CloseGameScreen();

    printf("RoboVac Rescue ended.\n");
    return 0;
}

