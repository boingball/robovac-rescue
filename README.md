# RoboVac Rescue

RoboVac Rescue is an AmigaOS C top-down robot hoover game using a custom 320x256 screen, cached tile blits, masked robot BOBs, an offscreen render bitmap, a room bitmap, WaitTOF frame pacing, and smooth fixed-point movement.

## Requirements and installing

- **Any Amiga with Kickstart 2.04 or later**, 68000 and up, OCS, ECS or AGA. Nothing is needed from Workbench's `LIBS:`: the pictures are read by the game itself (no datatypes) and only ROM libraries are opened.
- **Memory:** 1 MB of chip RAM (A500+, A600, an A500 with a 1 MB Agnus, any A1200). Everything plays, with the half-rate menu tune if there's no room for the full one. With only 512 KB of chip RAM the screens fit but the robots' frames and the sounds don't: the robots show as blank squares, silently.
- **Floppy:** write `RoboVac-Rescue.adf` to a disk (or a Gotek) and boot it. It starts by itself. On a 68000 the robots' frames take about 30 seconds to build at start-up ("LOADING..." shows meanwhile).
- **Hard disk:** unpack `RoboVac-Rescue.lha` anywhere and double-click `robovac`.
- **NTSC Amigas:** the game is 320x256, a PAL screen. It asks for a PAL screen when the machine offers one (ECS or AGA with the PAL monitor driver); otherwise the bottom of the playfield is out of sight. On a 60 Hz screen the game keeps to PAL time, so it runs at the speed it was made for.
- A printable controller guide is `RoboVac-Rescue-Controller-Guide.pdf` (from `docs/controller-guide.html`).

## Options

From the Shell, after the program's name (`robovac SPEED=HIGH BIGHEAD`), or as ToolTypes in the icon. The icon has them switched off, in brackets: remove the brackets in Workbench's Information window to use one.

- `SPEED=LOW`, `SPEED=NORMAL` or `SPEED=HIGH`: the game speed to start with (`4` on the title screen still cycles it).
- `BATTERY=EASY`, `BATTERY=NORMAL` or `BATTERY=HARD`: how long a charge lasts (as `E`, `S` and `H` on the title screen).
- `BIGHEAD`: big hoovers from the start (`G` toggles it in play).
- `NATIVE`: always the Amiga's own display. `RTG`: always the graphics card. With neither, the game opens on the card if Workbench is on one (Picasso96 or CyberGraphX, a PiStorm's included) and the card is fast enough. Kickstart 3.0 or later.
- `NOBRAND`: skips the boingball.uk screen.

## Controls

Several control schemes work at once; use whichever suits your setup.

- **Keyboard** - Player 1 moves with the arrow keys and shoots with `B`, `Space`, right `Alt` or right `Shift`; Player 2 moves with `Z` (left), `X` or `D` (down), `C` (right), `S` (up) and shoots with `V`, left `Alt`, left `Shift` or `Ctrl`.
- **Two players on one keyboard** - on an A1200's keyboard two keys in the same row of its key matrix aren't sent together at all (`Z`, `X`, `C` and `V` are one row), so moving left or right while pressing `V` can lose the shot. `Alt`, `Shift` and `Ctrl` are outside the matrix and are never blocked, so fire with those while moving; `D` is down in another row, for the low diagonals with `Z` and `C`.
- **One-button joystick** - move and press fire. Because menus need a second action, one-button sticks confirm/start by *holding* fire for about two seconds.
- **Two-button joystick** - the second button acts as the menu confirm/start button.
- **CD32 controller** (either port, in its 2-button joystick-compatible mode) - the red button fires and, in the AI difficulty/rival menus, also selects the highlighted entry; the blue button confirms/starts menus. The pad's extra shoulder buttons and Play/Pause are not read; use `Q` to pause.
- Holding two perpendicular directions together (e.g. up + right) fires a diagonal bolt instead of a straight one.

Each joystick stays disabled until its fire button is pressed; then `J1`/`J2` appears and that stick can move and fire on menus and during gameplay.

Detailed actions:

- Player 1: arrow keys move; `B` or `Space` shoots a bolt. On the title carousel, joystick 1 fire selects/focuses Player 1 instead of starting the match.
- Player 2: `Z` left, `X` down, `C` right, `S` up; `V` shoots a bolt.
- Title carousel:
  - By default this is a one-player game and Left/Right arrows choose Player 1's hoover.
  - Player 2 joins by pressing joystick 2 fire or `V`; the carousel switches to Player 2 selection.
  - Player 2 chooses with joystick 2 left/right or `Z`/`C`, then presses joystick 2 fire or `V` again to lock Player 2 and open the two-player AI rival prompt.
  - In the two-player AI prompt, choose `0`, `1`, `2`, or `3` AI rivals directly, or use Up/Down plus `Space` / Enter / the joystick blue (second) button / RMB. If you choose at least one AI rival, the next prompt asks for Easy / Normal / Hard AI difficulty.
- Start / advance menus:
  - On the title screen, start the match (or lock Player 2 if Player 2 is selecting) with `Space`/`Enter`, the joystick **blue (second) button**, RMB, or by holding fire for about two seconds. This opens the "how many AI rivals?" prompt (`0`-`3`, joystick up/down + fire/blue to choose) whether you're solo or in locked two-player mode - a joystick-only player is never stuck defaulting to 1 AI. Choosing at least one AI then opens the Easy / Normal / Hard difficulty prompt.
  - At the end of a round, continue to the next round with `Space`/`Enter`, joystick fire, or RMB.
  - At the end of a Robo Party mini-game, continue to the next cleaning round with `Space`/`Enter`, joystick fire, or RMB.
  - At the end of a match, return to the title screen with `Space`/`Enter`, joystick fire, or RMB.
- Pause: `Q` pauses during a cleaning round, RoboRace, RoboPuck, RoboHockey, Bumper Bots, Robo Bowling, Flood House, or bonus battle. The pause menu (Restart Level / Main Menu) is navigated with the arrow keys/joystick up-down and `Enter`/joystick fire/blue button; `Q` or `Esc` resumes (joystick has no resume shortcut - use the keyboard or select Main Menu).
- `R`:
  - During a match: reset the current cleaning round, race, or bonus battle.
- `1` / `2` / `3`: keyboard shortcut that skips the "how many rivals" prompt and jumps straight to the Easy / Normal / Hard difficulty prompt with that many AI rivals, from either the one-player title screen or the two-player AI prompt (where `0` is also available, and starts immediately with no AI).
- AI difficulty: Easy AI does not fire back, Normal AI fires only at close range, and Hard AI fires from longer range.
- `D`: hidden Hoover Mode: four AI hoovers clean the room using fresh random hoover variants and headings. They keep straight cleaning lines where possible, then use dirt/open-space/recent-path look-ahead to turn around walls, tables, and other hoovers. Any input returns to the title screen.
- `P`: Party Mode, from the title screen - see below.
- `Esc`: quit

## Demo / Attract Mode

Leave the title screen idle for 30 seconds to start the normal attract demo: 4 AI robots (Easy difficulty, so they don't shoot each other) clean a random room on their own, looping into a fresh room whenever one finishes instead of showing the normal round/match-end screens. Press `D` for the separate Hoover Mode, which randomises the four hoovers and their headings, uses intelligent straight-line cleaning patterns, and also loops through rooms. Any keypress, joystick input, or mouse click immediately drops back to the title screen.

## Party Mode

Press `P` on the title screen to skip straight into a match of nothing but Robo Party mini-games - no menus, no cleaning rounds. It plays every mini-game (RoboRace, RoboPuck, RoboHockey, Bumper Bots, Robo Bowling, Flood House) exactly once, in a shuffled order, solo plus three AI rivals on Normal difficulty, then ends on the normal match-end leaderboard (and offers the bonus round too, if anyone's total qualifies). A fast way to try or show off every party game in one sitting without playing a full match around them.

## Robot Super Powers

Every robot tracks a clean streak toward the super power tied to that robot variant. Standard powers trigger every 5 dirt tiles. EMP blast and dirt bomb escalate after each use, requiring 5 dirt tiles for the first trigger, 15 for the second, and 30 for later triggers:

- Dust Viper: double speed for 20 moves.
- Crumb Comet: storm bolt for 10 moves, letting the robot zap nearby rivals.
- Neon Nibbler: quad ghost for 20 moves, cleaning a 3x3 area and passing through walls/tables.
- Mote Marauder: EMP blast that briefly stuns every other robot while a fast 5-4-3-2-1 warning plays.
- Pixel Prowler: dirt bomb that drops up to 5 new dirt tiles onto open floor.
- Bristle Blitz: battery burst that instantly refills the robot.
- Static Sweep: wall smash for 20 moves, breaking interior wall tiles while moving.

The Dust Viper's speed effect leaves a short cached blitter motion trail behind the hoover. EMP also dims the room lighting, leaving the robot colours readable. Tables can be pushed one square when a hoover walks into them, provided the square behind them is clear; the winner screen records table shoves alongside score and round wins.

The HUD shows each robot's current clean-streak count in a bright accent colour, flashes `P` while a timed power is active, and announces each triggered power.

## Dirt Storm

Once per round, as the room is about to be fully cleaned, there's a chance a runaway broken hoover spins and glides smoothly in from the left wall, sweeping across a row and scattering fresh dirt behind it (ignoring walls, tables, and docks - it just flies straight through). It does this three times, on three different random rows, each with a short pause in between, giving a round extra life instead of ending it early. It flickers with the same warning-coloured sparks as a stunned hoover so it reads as visibly broken next to whichever of the seven normal hoover skins it happens to borrow, and its final off-screen frame is erased immediately. Hit it with an energy bolt at any point and the whole event stops dead, worth 5 bonus points.

## Big Head Mode

Press `G` at any time during play to toggle every robot to double size, purely for laughs - it is a clean 2x version of the original BOB with no added baseline/shadow. It stays on for everyone until you press `G` again and has no effect on collisions, cleaning radius, or anything else gameplay-related.

## Match Structure

- A solo match (no AI rivals) is 5 rounds. Every robot on the field beyond a 2-robot match adds 2 more rounds: 2 robots (e.g. 2 players, or 1 player + 1 AI rival) play 6 rounds, 3 play 8, 4 play 10, and so on.
- Robo Party interrupts the match after every cleaning round except the last, alternating cleaning round / party round the whole way through. RoboRace, RoboPuck, RoboHockey, Bumper Bots, Robo Bowling, and Flood House rotate randomly, without an immediate repeat.
- Each round picks a random room type.
- Dirt cleaned is scored as points.
- Hitting another robot with an energy bolt is worth 2 points. A bolted robot cannot be bolted again while stunned, and gets 2 seconds of bolt immunity after the stun ends so it can escape.
- Dirt targets scale up by active robot count: 1-2 robots get 20% more dirt than the base round target, 3 robots get 30% more, and 4+ robots get 40% more.
- Round winner = robot with the most points that round.
- After the last round, the final winner is the robot with the highest total points.
- The match-end screen zoom-pulses the winner with a large rotating robot image and shows score, round wins, and tables shoved before 2nd place, 3rd place, and the full leaderboard.

## Robo Party: RoboRace

After cleaning rounds 2 and 4, the match switches to a short Robo Party intermission. The first mini-game is RoboRace:

- Race two clockwise laps around a purpose-built kitchen circuit.
- All four coloured checkpoint gates must be crossed in order, so the central island cannot be shortcut.
- Dock/battery tiles are boost pads and give eight moves of turbo speed, using the cached blitter motion trail.
- Driving into a stationary rival shoves it one tile when the space behind it is clear, with a very short recovery stun.
- AI racers pathfind toward the next checkpoint gate and choose another lane if the pack blocks their preferred tile.
- The race has a 40-second limit. Once the first hoover finishes, the others get five more seconds to cross the line.
- First, second, and third earn 3, 2, and 1 bonus points respectively. These affect the match total but do not count as cleaning-round wins.
- Cornering now holds the old heading briefly, rotates through the diagonal, and carries a short visual drift into the new direction.

## Robo Party: RoboPuck

RoboPuck is a goal-scoring team game in a clean arena:

- Odd and even robot slots form two mirrored teams, so it naturally supports 1v1, 2v2, and mixed human/AI teams.
- Robots remain on the familiar grid while the puck is a masked BOB with smooth fixed-point movement, wall bounces, rolling resistance, and angled rebounds.
- AI robots approach from behind the puck and drive it toward the opposing goal.
- The first team to 3 goals wins. Otherwise the team leading after 3 minutes wins; a tie goes to sudden-death overtime.
- Every winning-team robot earns 3 match points and every other robot earns 1 point.
- Whoever last touched the puck before it crosses the line gets their name flashed on the HUD alongside the goal.

## Robo Party: RoboHockey

RoboHockey is a Shufflepuck-style team game on a narrow vertical table:

- Odd and even robot slots form two mirrored teams. Team 1 defends the top goal and team 2 defends the bottom, and each team is confined to its own half of the table - the halfway line cannot be crossed, so there is no goaltender sneaking upfield.
- The puck bounces off the side walls and picks up an angled kick from wherever it is touched, same fixed-point physics as RoboPuck.
- Fire doubles as an EMP-charged power shot: standing within range of the puck with the move off cooldown sends it rocketing away far faster than an ordinary touch, flashes the puck, and briefly stuns any rival caught nearby.
- The first team to 5 goals wins. Otherwise the team leading after 2 minutes wins; a tie goes to sudden-death overtime.
- Every winning-team robot earns 3 match points and every other robot earns 1 point.
- Whoever last touched the puck before it crosses the line gets their name flashed on the HUD alongside the goal.

## Robo Party: Bumper Bots

Bumper Bots is a free-for-all elimination game on a tiny floor "rug" surrounded by the abyss:

- Every robot spawns spread around a small arena; walking off the edge on your own is blocked, same as any wall.
- Shoulder-barge a rival by walking into them to shove them one tile back. Fire an energy bolt to knock them back three tiles instead, in whatever direction (including diagonals) it was fired.
- A robot pushed past the edge of the rug falls off and is eliminated instantly - watch your footing near the border.
- The match lasts up to 1 minute, or ends the moment only one robot remains standing.
- Knocking a rival off the rug earns the attacker 5 bonus points immediately, on top of the usual 3/2/1 placement points at the end.
- The HUD flashes who KO'd whom (or "FELL OFF" for an unassisted tumble) each time a robot is eliminated.

## Robo Party: Robo Bowling

Robo Bowling is a team scramble for a shared rack of ten "pins":

- A classic ten-pin triangle sits in the middle of an open arena, built from the same table furniture the normal cleaning game shoves around - only here driving into one knocks it flat instead of sliding it.
- Odd and even robot slots form two teams, same as RoboPuck and RoboHockey, but there is no half-line - anyone can go for any pin, so the AI beelines for whichever one is closest.
- Knocking down a pin scores for whichever robot hit it, immediately and permanently - pins do not reset mid-round.
- The round ends the moment the rack is empty or the 90-second clock runs out; most pins down wins.
- Every winning-team robot earns 3 match points and every other robot earns 1 point.

## Robo Party: Flood House

Flood House is a 30-second scramble to fort up your home before the water rises:

- Every robot gets a fixed home tile. Walking onto any block - loose on the floor, or already stacked in someone's wall - steals it into your carry (max 2 at a time). Bumping a rival who is currently carrying also raids a block straight out of their carry slots.
- Fire places one carried block onto the tile you are facing, stacking up to 3 high on that tile (with the current height shown as a number on the stack).
- Blocks never actually block movement - walking onto one just steals it - so building only ever happens deliberately, with fire.
- When the 30-second clock runs out, survival is structural and per-robot: if every one of the 4 tiles orthogonally adjacent to your own home has a block on it (any height), the water can't reach you and you are safe. Missing even one side means you get flooded.
- Ranking reuses Bumper Bots' scoring pattern: safe robots always outrank flooded ones, tiebroken within each group by total blocks owned (carried plus everything built on your own walls) - "driest" wins. Top three get 3/2/1 match points.

The intro, active mini-game, and result screen use separate game states so more Robo Party games can be added without changing the normal cleaning-round flow.

## Bonus Round

If any robot has more than 50 total points after the last regular round, the leaderboard offers an optional bonus battle. All robots enter a clean room with charging docks around the edges. A giant 3x rotating hover boss moves around the middle of the room, alternating between a diagonal bounce, a horizontal sweep, a vertical sweep, and an outward spiral from the arena centre every few seconds. Human players recharge on docks and shoot bolts at the boss; each boss hit adds 2 points to the shooter. The boss disappears after 80 hits, then the final scoreboard is shown and the winner is recalculated from the final totals. A near-full run-over gives a single 5-second stun/penalty per contact, with a cooldown so the slow-moving boss cannot stack repeated penalties while it overlaps a robot; a glancing/angled touch only stops the robot and shoves it back a tile. Walking into a teammate who is out of charge shoves them one tile further along instead of just blocking, so a stranded robot can be nudged back toward a dock. At random points the room also dips into a few seconds of near-darkness, leaving only the robots'/boss's light-coloured highlights and the on-screen status text visible.

## Room Types

Randomly selected each round:

1. Living Room
2. Dining Room
3. Kitchen
4. Bathroom
5. Bedroom

Each room has a different obstacle/furniture layout on the same 20x14 grid.

## Dirt Scaling Per Round

Dirt increases each round:

- Round 1: 14
- Round 2: 20
- Round 3: 26
- Round 4: 32
- Round 5: 38

Hoovers now start at a calmer base speed so a room lasts longer; the double-speed power remains noticeably faster. The title carousel keeps its normal full-speed animation after J1 is enabled.

Dirt only spawns on valid floor tiles (not walls, furniture, docks, or robot spawn/dock tiles).

## Robot, Battery, and Dock Rules

- Supports one or two human players plus configurable AI rivals.
- Every robot has its own battery.
- Player battery is managed manually by movement, and every dirt tile sucked up costs one extra battery point.
- AI robots monitor their own battery and return to their own dock when low (<= 25), then resume cleaning after recharge.
- Recharging only occurs on each robot's own dock.
- Dock positions:
  - Player 1: top-left
  - Player 2: bottom-right
  - AI rivals: remaining dock positions, starting with top-right and bottom-left

## Startup Title Image

The startup/title screens look for an optional uncompressed 8SVX menu-music sample at:

- `PROGDIR:samples/RoboVacRescueMenu.8svx`

On startup the whole track is loaded into memory (Fast RAM when there is some) and streamed to Paula through two small chip-RAM buffers across channels 1 and 4 while the startup title image or main title menu is visible, playing until a match starts. The game's own sounds are loaded first. If there is no room for the full track (about 800 KB), the game tries `PROGDIR:samples/RoboVacRescueMenuShort.8svx` (about 320 KB) and then `PROGDIR:samples/RoboVacRescueMenuLow.8svx`, the short track at half rate (about 156 KB, made by `tools/make_low_menu.py`), which is the one on the boot floppy.

Round starts and gameplay also look for optional uncompressed 8SVX samples:

- `PROGDIR:samples/getready.8svx` plays once on the first audio channel when the 3-2-1 overlay appears and is stopped when GO appears.
- `PROGDIR:samples/countdown.8svx` plays the three 3-2-1 beeps on a second audio channel and is clamped to the 3-2-1 overlay length so any trailing audio is cut before GO.
- The get-ready and countdown samples are stopped when GO appears, then `PROGDIR:samples/go.8svx` plays once on the GO audio channel while gameplay unlocks immediately.
- `PROGDIR:samples/mainmusic-lo.8svx` starts as soon as GO appears and loops using the 8SVX repeat section until the level ends, using Paula channels 1 and 4.
- `PROGDIR:samples/boltfire.8svx` plays once whenever a player fires an energy bolt, using Paula channel 3.
- `PROGDIR:samples/hoover-go-loop-low.8svx` loops while at least one hoover is moving and stops when all hoovers are stationary, using Paula channel 2.
- `PROGDIR:samples/goal.8svx` plays once whenever a team scores in RoboPuck or RoboHockey, using Paula channel 3 (shares it with `boltfire.8svx`, since the two never trigger back to back).

On startup, the game looks for a 32-colour ILBM title image at:

- `PROGDIR:tiles/robovac-title.iff`

The expected artwork size is `300x100`, which is centred on the 320x256 custom screen. Because this image can use its own 32-colour palette, RoboVac Rescue temporarily loads the embedded title image palette for the startup splash, then fades the palette while blitting from a prebuilt rotation-frame cache before restoring the normal game palette for the main menu. Palette index `0` is treated as transparent/background by the title effect; the engine does not try to infer or remap a background colour from the image corners. The rotation frames are generated once at startup, so the intro playback path uses cached bitmaps and blitter copies rather than per-pixel redraws every frame. If the file is missing, the game skips the splash and opens directly on the menu.

## Tilesheet (ILBM)

The engine now attempts to load a 16-colour ILBM tilesheet from:

- `PROGDIR:tiles/world-tile.iff`

Expected layout is a horizontal `128x16` strip containing eight `16x16` tiles in this exact order:

0. floor
1. wall
2. dirt
3. dock
4. furniture/table
5. obstacle variant
6. cleaned sparkle / bonus
7. spare/marker

If loading fails (missing file, wrong format, or too small), RoboVac Rescue falls back to its built-in generated tiles so gameplay still works.

## Robot Sprites and Palette

Robot variants are loaded from `PROGDIR:tiles/airobot1.iff` through `PROGDIR:tiles/airobot7.iff`. The title screen displays these variants in a double-size player-select carousel, and the Left/Right arrows choose which variant becomes the main player robot. The engine builds rotated frames at startup; `airobot7.iff` is expected to face down in its source art, so its generated directions are:

- source/down image: down-ready/load pose
- 90 degrees: left
- 180 degrees: up
- 270 degrees: right

Robot art is copied into the upper half of the 32-colour screen palette (`16-31`). The first robot IFF still provides the fallback robot colours, but the engine now also looks for a Deluxe Paint/IFF palette file at:

- `PROGDIR:tiles/robopal2.pal`

When present, its `CMAP` colours replace robot palette entries `16-31`, so a one-colour tweak such as changing DPaint palette index `13` to blue only needs to be saved in `robopal2.pal`; the colour does not need to be re-saved into every robot IFF as long as all robot images keep using the same palette indexes.

## Build

RoboVac Rescue uses Bebbo's `m68k-amigaos-gcc` cross-compiler.

To compile the game binary:

```bash
make clean
make
```

The Makefile currently builds the equivalent of:

```bash
m68k-amigaos-gcc -s -Os -mcrt=nix20 -o robovac robovac.c
```

`-mcrt=nix20` (libnix) matters: newlib's startup opens `mathieeedoubbas.library` from `LIBS:`, which a boot floppy or a bare Kickstart doesn't have.

Other targets:

- `make adf` - `release/RoboVac-Rescue.adf`, a bootable FFS floppy (Kickstart 2.04+) made by `tools/mkadf.py`.
- `make lha` - `release/RoboVac-Rescue.lha`: the release drawer and its icon.
- `make guide` - prints `docs/controller-guide.html` to `docs/RoboVac-Rescue-Controller-Guide.pdf` with headless Chrome.

### Build a clean Amiga release drawer

For copying to a real Amiga or WinUAE, use the release target instead of copying the whole Git repository:

```bash
make release-clean
make clean
make release
```

This creates:

```text
release/RoboVac-Rescue/
```

containing the compiled `robovac` executable and its icon (`robovac.info`, the owner's colour icon with the option ToolTypes), `README.md`, the controller guide, and the files the game loads from `tiles/` and `samples/` (the PNG sources and unused takes stay in the repository), with the drawer icon `release/RoboVac-Rescue.info` beside it. Source files, `.git`, GitHub Actions files and other development clutter are not copied into the release drawer.

You can override the drawer name when needed:

```bash
make release RELEASE_NAME=RoboVac-Rescue-v1.0
```

which creates:

```text
release/RoboVac-Rescue-v1.0/
```

After that, copy the generated release drawer to the Amiga rather than the repository itself.
