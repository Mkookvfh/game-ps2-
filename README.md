# game‑ps2‑ (Mueang Isara — Valley Walk)

> Homebrew 2D nature walk for PlayStation 2, built with gsKit and the PS2SDK.

## Important Notice

This is a fan-made PlayStation 2 homebrew project for personal development and testing.

## 🎮 What the game is

**Valley Walk** is a quiet 2D side-view exploration game. There are no enemies or combat. You walk, jump, talk to villagers and finish tasks across seven valleys. All in-game menus, objectives, notices and dialogue are displayed in Thai:

1. **Meadow Gate** — flower fields, two houses, Grandma Yai.
2. **Bamboo Grove** — tall bamboo, falling leaves, cutters and herbalists.
3. **River Crossing** — the broken wooden bridge, lamps and the fisher Som.
4. **Mist Ridge** — morning mist, sheep, weavers, shepherd Kham at dawn.
5. **Sunset Shrine** — the old shrine hall, keeper Mae and the drum terrace.
6. **Pine Hollow** — soft needle paths, owl watchers and lamp posts.
7. **Cloud Pool** — the high pool, star counters and the last quiet water.

Each valley has its own ground, colours and trail. Walk off the right side of a valley to reach the next one. A new valley stays locked until you finish enough tasks.

## 💾 Save to the memory card

Progress is saved on the PlayStation 2 memory card in **port 1, slot 1**. The game makes its own folder, `BESLES-00001MUEANG`, with `save.dat` and `icon.sys` inside. The folder and the icon file are written once; later saves only rewrite `save.dat`.

The save holds everything that matters:

- the valley you stand in and your place on the trail,
- the day, the hour and the minutes,
- the task you are on and every task you finished,
- the gates you touched and the herbs, lamps and flowers you took,
- your growing bonds with villagers,
- your measured play time,
- your sound and rumble choices.

When it saves:

- **after every finished task**,
- **after a villager bond grows**,
- **at the start of a new day**,
- **every 60 seconds of walking**,
- **when you press START**.

Autosave is quiet: it writes the card and shows no message, so it never covers a quest or a dialog. The message `SAVED TO MEMORY CARD` shows only when you press START yourself.

Every write is read back and checked. If the card is missing, full or slow, the game keeps playing. Nothing freezes and the old save stays as it was. Autosave then stops and waits, so the game does not hammer a broken card. Press START again when the card is fixed: the screen says `SAVED TO MEMORY CARD` or `SAVE FAILED - CHECK CARD IN PORT 1`.

If the save file itself is damaged at boot, the title screen says `SAVE FILE DAMAGED - A NEW WALK REPLACES IT`, and the bad file is not loaded.

At start the game reads the card and shows a small title screen. Choose **CONTINUE** to go back to your saved walk (the screen shows the saved day and play time), or **NEW WALK** to begin again. Up and down move the choice, Cross confirms. If the card is empty or missing, the game goes straight to a new walk and saves nothing until a card answers.

A save from another version does not load: the file has a checksum and a version number, and a broken or old file is refused without touching your walk.

## 👥 Villagers, schedules and bonds

Sixteen villagers live in the valleys. Each one has three time slots of his or her own day. They move to a different place and do a different thing as the hours pass:

- YAI — house in the morning, flower field at noon, well in the afternoon.
- LHIN — cuts bamboo, stacks poles, sits by the hut.
- NOK — carries post, walks the far trail, rests by the poles.
- SOM — checks nets, fishes from 14:00, cooks dinner.
- KHAM — watches the sunrise from the ridge top, walks the sheep, leads them home.
- MAE — sweeps the gate, keeps the hall, lights the lamps at dusk.
- BAN, PIM, TON, DEE, FAH and RIW each have their own three slots.
- SIW, PHON, MALI and CHIT live in the pine hollow and by the cloud pool.

If you come at the wrong hour, nobody is there. Hold **L1** to rest and skip time quickly. Each villager remembers you: a first conversation begins a bond, repeated conversations on later days deepen it, and dialogue changes as trust grows. The journal tracks how many villagers know you. The name and current activity of a villager appear above them when you come close.

The PS2 build includes a compact Thai bitmap font generated from GNU FreeSerif, so Thai text and combining marks render without a runtime font module. The font notice and license are in `assets/`.

## 🔊 Sound

The game makes its own short tones in code. There are no sound files and no music. Five sounds play on the PS2:

- **footsteps** — one soft thud every few steps, faster when you run,
- **pickup** — a small rise when you take a herb, a lamp or a flower,
- **task done** — two clear notes after a finished task,
- **saved** — a short rising pair when START writes the card,
- **save failed** — a low buzz when the card write fails,
- plus the pad rumbles for a task and for a manual save, unless rumble is off.

Autosave makes no sound, so it never covers a dialog.

The mixer runs on the EE and sends 22 050 Hz stereo blocks to the SPU2 through `audsrv`. The `audsrv.irx` module is built into the ELF by the Makefile, so the game needs no extra file on the card or the disc. If the audio driver does not start, the game prints one line and plays without sound. It does not stop.

Sound and rumble have a switch on the title screen: `SOUND ON/OFF` and `RUMBLE ON/OFF`. Up and down choose a row, left and right change an option, Cross confirms. The choices are written to the memory card when a save is on the card, so the next boot keeps them.

## 🕹️ Controls (PS2)

- D‑pad left / right or left stick: walk
- R1: run
- Cross: jump
- Circle: talk, pick up a herb, light a lamp, read a gate, or close dialogue
- Hold L1: rest and pass time quickly
- START: save now
- SELECT: open the field journal
The pad rumbles for a moment when a task is done, and again when a manual save works or fails. Rumble stays silent when it is switched off.

Title screen: up and down choose a row, left and right change `SOUND` or `RUMBLE`, Cross confirms `CONTINUE`, `NEW WALK` or an option.

## 🎯 Tasks, on‑screen text and ending

The game shows your task at all times:

- Top left: the valley name, the day, the clock and your measured play time.
- Top right: `TASK n OF 32`, the valley of the task, the task name and a hint, plus progress dots.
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
- how many villagers you have met,
- all seven valleys with `OPEN` or `LOCKED` and how many of their tasks are done,
- a map of the whole trail with a gold mark for your place,
- the task you are on, with its hint.

The walk pauses while the page is open. SELECT, Cross or Circle closes it.

## ⏱️ Measured play time

`tests/story_check.c` walks the whole task chain on a PC at run speed, waits for the hours with L1, and counts the frames at 60 frames a second:

```
frames: 123494  ->  34:18 measured
waiting for hours: 13:03  walking and talking: 21:15
```

The host run completes all 32 tasks in about **34 minutes** at run speed, including the faster L1 waits. A player who reads the dialogue and explores at their own pace will take longer.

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
gcc -std=gnu99 -O1 -DSAVE_HOST_TEST -I. -Isrc tests/story_check.c src/save.c -lm -o /tmp/story_check
cd /tmp && ./story_check

gcc -std=gnu99 -O1 -DSAVE_HOST_TEST -I. -Isrc tests/save_check.c src/save.c src/story.c -lm -o /tmp/save_check
cd /tmp && ./save_check

gcc -std=gnu99 -O1 -DSOUND_HOST_TEST -I. -Isrc tests/sound_check.c src/sound.c -lm -o /tmp/sound_check
/tmp/sound_check

gcc -std=gnu99 -Wall -Wextra -Werror -Isrc tests/thai_text_check.c -o /tmp/thai_text_check
/tmp/thai_text_check
```

The first check validates every task, walks the full chain, verifies villager bond progression and round-trips the save struct. The second check acts like a good card, a missing card, a full card, a short file, a changed byte and a file from another version, and checks that the sound and rumble choices come back. `-DSAVE_HOST_TEST` uses a plain `save.dat` file instead of the memory card.

The third check runs the sound mixer with no PS2 audio: it plays each sound, measures its length and its level, and checks that the off switch gives silence and cuts the tones. It cannot hear anything: the real PS2 output is not tested here.
The Thai text check verifies UTF-8 decoding, glyph advances, combining marks, digits and malformed input fallback.

The Thai glyph header is checked in, so normal PS2 builds do not need FreeType. To regenerate it, install FreeType development headers and GNU FreeSerif, then run:

```bash
gcc -std=c99 -O2 tools/generate-thai-font.c $(pkg-config --cflags --libs freetype2) -o /tmp/generate-thai-font
/tmp/generate-thai-font /path/to/FreeSerif.ttf > src/thai_font.h
```

## 📁 Layout

- `src/scene3d.c` — the engine: sky and light by the hour, valley palettes, terrain, river, bridge, shrine, plants, 2D pixel sprites for the walker and the villagers (14x22 pixels, four leg frames: standing, two walk frames and a jump), Thai/ASCII bitmap text, title screen and HUD.
- `src/thai_font.h`, `src/text_layout.h` — the Thai glyph data and UTF-8 layout used by the PS2 renderer.
- `tools/generate-thai-font.c` — optional FreeType tool to regenerate Thai glyph data from GNU FreeSerif.
- `assets/FONT-NOTICE.txt`, `assets/GPL-3.txt` — attribution and license for the generated Thai font glyphs.
- `src/story.c`, `src/story.h` — valleys, villager schedules, props, the 32 tasks and the ending text.
- `src/save.c`, `src/save.h` — the save struct that both sides use, the checksum and the memory card file.
- `src/sound.c`, `src/sound.h` — the five tones, the small mixer, the off switch and the audsrv hook to the SPU2.
- `tests/story_check.c` — host check for content and the task chain.
- `tests/save_check.c` — host check for a missing card, a full card, a damaged file and another version.
- `tests/sound_check.c` — host check for the mixer, the tone lengths and the off switch.
- `screenshots/` — frames from an earlier English UI build, taken with a software renderer rather than a real PS2.
- `src/main.c`, `src/player.c`, `src/ai_npc.c`, `src/combat.c` — an older, unused prototype; these files are not part of the Valley Walk build.
- `src/world.c`, `src/world.h` — old city/era data, not used by the current build.
- `.github/workflows/build.yml` — PS2 ELF build.
