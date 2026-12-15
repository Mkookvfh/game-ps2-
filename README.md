# game‑ps2‑ (Mueang Isara — Valley Walk)

> Homebrew 2D nature walk for PlayStation 2, built with gsKit and the PS2SDK.

## ⚠️ Important Notice

This is a fan‑made project for personal development and testing only. **Not for sale or commercial distribution.** Not affiliated with Ubisoft.

## 🎮 What the game is

**Valley Walk** is a slow 2D side‑view exploration game. There are no enemies and no fighting. You walk, jump, talk to villagers and finish tasks in seven valleys:

1. **Meadow Gate** — flower fields, two houses, Grandma Yai.
2. **Bamboo Grove** — tall bamboo, falling leaves, cutters and herbalists.
3. **River Crossing** — the broken wooden bridge, lamps and the fisher Som.
4. **Mist Ridge** — morning mist, sheep, weavers, shepherd Kham at dawn.
5. **Sunset Shrine** — the old shrine hall, keeper Mae and the drum terrace.
6. **Pine Hollow** — soft needle paths, owl watchers and lamp posts.
7. **Cloud Pool** — the high pool, star counters and the last quiet water.

Each valley has its own ground, colours and trail. Walk off the right side of a valley to reach the next one. A new valley stays locked until you finish enough tasks.

## 💾 Save to the memory card

Progress is saved on the PlayStation 2 memory card in **port 1, slot 1**. The game makes its own folder, `BESLES-00001MUEANG`, with up to three save files (`save.dat`, `save1.dat`, `save2.dat`) and one `icon.sys`. The folder and the icon file are written once; later saves only rewrite `save.dat`.

The save holds everything that matters:

- the valley you stand in and your place on the trail,
- the day, the hour and the minutes,
- the task you are on and every task you finished,
- the gates you touched and the herbs, lamps and flowers you took,
- your measured play time,
- your sound and rumble choices.

When it saves:

- **after every finished task**,
- **at the start of a new day**,
- **every 60 seconds of walking**,
- **when you press START**.

Autosave is quiet: it writes the card and shows no message, so it never covers a quest or a dialog. The message `SAVED TO MEMORY CARD` shows only when you press START yourself.

Every write is read back and checked. If the card is missing, full or slow, the game keeps playing. Nothing freezes and the old save stays as it was. Autosave then stops and waits, so the game does not hammer a broken card. Press START again when the card is fixed: the screen says `SAVED TO MEMORY CARD` or `SAVE FAILED - CHECK CARD IN PORT 1`.

If the save file itself is damaged at boot, the title screen says `SAVE FILE DAMAGED - A NEW WALK REPLACES IT`, and the bad file is not loaded.

At start the game reads the card and shows a small title screen. Choose **CONTINUE** to go back to your saved walk (the screen shows the saved day and play time), or **NEW WALK** to begin again. Up and down move the choice, Cross confirms. If the card is empty or missing, the game goes straight to a new walk and saves nothing until a card answers.

A save from another version does not load: the file has a checksum and a version number, and a broken or old file is refused without touching your walk.

## 👥 Villagers and their own schedule

Sixteen villagers live in the valleys. Each one has three time slots of his or her own day. They move to a different place and do a different thing as the hours pass:

- YAI — house in the morning, flower field at noon, well in the afternoon.
- LHIN — cuts bamboo, stacks poles, sits by the hut.
- NOK — carries post, walks the far trail, rests by the poles.
- SOM — checks nets, fishes from 14:00, cooks dinner.
- KHAM — watches the sunrise from the ridge top, walks the sheep, leads them home.
- MAE — sweeps the gate, keeps the hall, lights the lamps at dusk.
- BAN, PIM, TON, DEE, FAH and RIW each have their own three slots.
- SIW, PHON, MALI and CHIT live in the pine hollow and by the cloud pool.

If you come at the wrong hour, nobody is there. Hold **L1** to rest on the spot and pass the hours fast. While L1 is held, the clock moves one game minute per frame at 60 frames a second: about one game hour each real second, and a whole day in 24 seconds. Release L1 at the hour you want. The HUD shows `RESTING - TIME PASSES FAST` while the clock is racing. Time still moves in whole minutes, so villager hours, task windows, day rollover and the herb, lamp and flower regrowth all stay in step. The save format is unchanged, so a save made before or after a fast wait keeps the same day, clock and progress. The name and the current activity of a villager show above them when you come close.

## 🔊 Sound

The game makes its own short tones in code. There are no sound files and no music. Five sounds play on the PS2:

- **footsteps** — one soft thud every few steps, faster when you run,
- **pickup** — a small rise when you take a herb, a lamp or a flower,
- **task done** — two clear notes after a finished task,
- **saved** — a short rising pair when START writes the card,
- **save failed** — a low buzz when the card write fails,
- **ambient drone** — a low continuous tone in the valleys, on or off,
- plus the pad rumbles for a task and for a manual save, unless rumble is off.

Autosave makes no sound, so it never covers a dialog.

The mixer runs on the EE and sends 22 050 Hz stereo blocks to the SPU2 through `audsrv`. The `audsrv.irx` module is built into the ELF by the Makefile, so the game needs no extra file on the card or the disc. If the audio driver does not start, the game prints one line and plays without sound. It does not stop.

Sound and rumble have a switch on the title screen: `SOUND ON/OFF` and `RUMBLE ON/OFF`. Up and down choose a row, left and right change an option, Cross confirms. The choices are written to the memory card when a save is on the card, so the next boot keeps them.

## 🕹️ Controls (PS2)

- D‑pad left / right or left stick: walk
- R1: run
- Cross: jump
- Circle: talk, pick up a herb, light a lamp, read a gate
- L1 (hold): rest and pass the time fast (about one game hour per real second)
- START: save now
- SELECT: open the field journal
The pad rumbles for a moment when a task is done, and again when a manual save works or fails. Rumble stays silent when it is switched off.

Title screen: up and down choose a row, left and right change `SOUND` or `RUMBLE`, Cross confirms `CONTINUE`, `NEW WALK` or an option.

## 🎯 Tasks, on‑screen text and ending

The game shows your task at all times:

- Top left: the valley name, the day, the clock and your measured play time.
- Top right: `TASK n OF 32`, the valley of the task, the task name and a hint, plus progress dots. A long task name wraps to a second full line, and the hint, waypoint line and dots move down below it. One gold waypoint line below the hint shows the way: `RIGHT 48 STEPS  BAMBOO GROVE`, `LEFT 32 STEPS  MEADOW GATE` or `AT THE SPOT  MEADOW GATE`. One step is 20 trail units. The line follows the live goal: the next unvisited gate, the nearest wanted herb, lamp or flower, or the villager at the task hour. It is hidden when all tasks are done.
- Bottom: the controls.
- Gold box: `QUEST DONE` when a task is finished, or `SAVED TO MEMORY CARD`.
- Red frame: `CAUGHT BY THE RIVER` when you stand in the river too long.
- Snow‑white box: villagers speak here when you press Circle.
- `TRAIL LOCKED. FINISH THE TASK` at the end of a valley that is not open yet.

There are 32 tasks in a fixed chain, in six kinds: touch three gates, talk to a villager at the right hour, pick up herbs, flowers or lamps, gather any objects in a valley, stand in a valley after dark, and reach the next valley. Herbs, lamps and flowers grow back at the start of every day, so a task can always be finished.

The last task sends you back to the shrine for a morning word with Mae. That plays the ending screen, `THE SEVEN VALLEYS WAKE`. Press Cross to walk again.

## 📖 The field journal (SELECT)

SELECT opens a page over the trail:

- your play time, the day and the clock,
- all seven valleys with `OPEN` or `LOCKED` and how many of their tasks are done,
- a map of the whole trail with a gold mark for your place and a teal arrow for the current goal,
- a teal `WAYPOINT` line under the map with the direction, steps and goal valley,
- the task you are on, with its hint.

The walk pauses while the page is open. SELECT, Cross or Circle closes it.

## ⏱️ Measured play time

`tests/story_check.c` walks the whole task chain on a PC at run speed, holds L1 while waiting for the hours, and counts the frames at 60 frames a second:

```
frames: 35953  ->  9:59 measured
waiting for hours: 1:47  walking and talking: 8:12
```

With L1 held, one rest frame is one game minute, so the clock moves at about one game hour each real second and a whole day takes 24 seconds. The fastest walk through the 32 tasks takes about **10 minutes**: about 8 minutes of walking and talking, and under 2 minutes of waiting for villagers or for a new day. A player who reads the text, looks around and takes the long route needs about two to three times that, so about **20 to 30 minutes** with fast wait. Without fast wait the same walk takes much longer. This is not the 20 to 30 hours of a large game: the chain is long for a homebrew walk, not long for a big title.

## 🛠️ Build

### GitHub Actions

Push to `main` or to the `freebuff` branch, or run the `MUEANG ISARA PS2 Boot Build` workflow by hand. The workflow builds `MueangIsara.elf` in the `ps2dev/ps2dev` container and uploads it as an artifact.

### Local

```bash
git clone https://github.com/Mkookvfh/game-ps2-.git
cd game-ps2-
make
```

`make` needs the PS2DEV SDK and gsKit (`$PS2SDK`, `$GSKIT`). The build links `libmc` for the memory card and `libaudsrv` for the sound, builds `audsrv.irx` into the ELF with `bin2c`, and makes `MueangIsara.elf`. Run it on a PS2 or in PCSX2.

### Host check for the story and the save format

```bash
gcc -std=gnu99 -O1 -DSAVE_HOST_TEST -I. -Isrc tests/story_check.c src/save.c src/hud_layout.c -lm -o /tmp/story_check
cd /tmp && ./story_check

gcc -std=gnu99 -O1 -DSAVE_HOST_TEST -I. -Isrc tests/save_check.c src/save.c src/story.c -lm -o /tmp/save_check
cd /tmp && ./save_check

gcc -std=gnu99 -O1 -DSOUND_HOST_TEST -I. -Isrc tests/sound_check.c src/sound.c -lm -o /tmp/sound_check
/tmp/sound_check
```

The first check validates every task, walks the full chain with the L1 fast wait, and round-trips the save struct. It also checks that every full task title and hint fits the HUD task panel without touching the waypoint line or dots, the waypoint for every task, live pointer changes, cross-valley direction and the finished walk. It also checks normal and fast clock rates, day rollover with prop regrowth, talk and night windows, and loading a save made after a fast wait. The second check acts like a good card, a missing card, a full card, a short file, a changed byte and a file from another version, and checks that the sound and rumble choices come back. `-DSAVE_HOST_TEST` uses a plain `save.dat` file instead of the memory card.

The third check runs the sound mixer with no PS2 audio: it plays each sound, measures its length and its level, and checks that the off switch gives silence and cuts the tones. It cannot hear anything: the real PS2 output is not tested here.

## 📁 Layout

- `src/scene3d.c` — the engine: sky and light by the hour, valley palettes, terrain, river, bridge, shrine, plants, 2D pixel sprites for the walker and the villagers (14x22 pixels, four leg frames: standing, two walk frames and a jump), bitmap font, title screen and HUD.
- `src/story.c`, `src/story.h` — valleys, villager schedules, props, the 32 tasks and the ending text.
- `src/save.c`, `src/save.h` — the save struct that both sides use, the checksum and the memory card file.
- `src/sound.c`, `src/sound.h` — the five tones, the small mixer, the off switch and the audsrv hook to the SPU2.
- `src/hud_layout.c`, `src/hud_layout.h` — pixel-font wrapping and task panel positions shared by the HUD and the host check.
- `tests/story_check.c` — host check for content, the task chain, HUD layout, L1 fast wait and the save round trip.
- `tests/save_check.c` — host check for a missing card, a full card, a damaged file and another version.
- `tests/sound_check.c` — host check for the mixer, the tone lengths and the off switch.
- `screenshots/` — frames taken from a software renderer, not from a real PS2.
- `src/world.c`, `src/world.h` — old city/era data, not used by the current build.
- `.github/workflows/build.yml` — PS2 ELF build.
