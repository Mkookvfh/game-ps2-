# game‑ps2‑ (Mueang Isara — Valley Walk)

> Homebrew 2D nature walk for PlayStation 2, built with gsKit and the PS2SDK.

## ⚠️ Important Notice

This is a fan‑made project for personal development and testing only. **Not for sale or commercial distribution.** Not affiliated with Ubisoft.

## 🎮 What the game is

**Valley Walk** is a slow 2D side‑view exploration game. There are no enemies and no fighting. You walk, jump, talk to villagers and finish tasks in five valleys:

1. **Meadow Gate** — flower fields, two houses, Grandma Yai.
2. **Bamboo Grove** — tall bamboo, falling leaves, cutters and herbalists.
3. **River Crossing** — the broken wooden bridge, lamps and the fisher Som.
4. **Mist Ridge** — morning mist, sheep, weavers, shepherd Kham at dawn.
5. **Sunset Shrine** — the old shrine hall, keeper Mae and the drum terrace.

Each valley has its own ground, colours and trail. Walk off the right side of a valley to reach the next one. A new valley stays locked until you finish enough tasks.

## 👥 Villagers and their own schedule

Twelve villagers live in the valleys. Each one has three time slots of his or her own day. They move to a different place and do a different thing as the hours pass:

- YAI — house in the morning, flower field at noon, well in the afternoon.
- LHIN — cuts bamboo in the morning, stacks poles at noon, sits by the hut in the evening.
- NOK — carries post, walks the far trail, rests by the poles.
- SOM — checks nets early, fishes from 14:00, cooks dinner.
- KHAM — watches the sunrise from the ridge top, walks the sheep, leads them home.
- MAE — sweeps the gate, keeps the hall, lights the lamps at dusk.
- BAN, PIM, TON, DEE, FAH and RIW each have their own three slots.

If you come at the wrong hour, nobody is there. Press **L1** to rest on the spot and let the hours pass. The name and the current activity of a villager show above them when you come close.

## 🕹️ Controls (PS2)

- D‑pad left / right or left stick: walk
- R1: run
- Cross: jump
- Circle: talk, pick up a herb, light a lamp, read a gate
- L1: rest and pass the time

## 🎯 Tasks, on‑screen text and ending

The game shows your task at all times:

- Top left: the valley name, the day and the clock.
- Top right: `TASK n OF 18`, the valley of the task, the task name and a hint, plus progress dots.
- Bottom: the controls.
- Gold box: `QUEST DONE` when a task is finished.
- Red frame: `CAUGHT BY THE RIVER` when you stand in the river too long.
- Snow‑white box: villagers speak here when you press Circle.
- `TRAIL LOCKED. FINISH THE TASK` at the end of a valley that is not open yet.

There are 18 tasks in a fixed chain: touch three gates, talk to a villager at the right hour, pick up herbs, flowers or lamps, and reach the next valley. The last task sends you back to the meadow for a word with Yai at dawn. That plays the ending screen, `THE VALLEY WAKES`. Press Cross to walk again.

## 🛠️ Build

### GitHub Actions

Push to `main` or to the `freebuff` branch, or run the `MUEANG ISARA PS2 Boot Build` workflow by hand. The workflow builds `MueangIsara.elf` in the `ps2dev/ps2dev` container and uploads it as an artifact.

### Local

```bash
git clone https://github.com/Mkookvfh/game-ps2-.git
cd game-ps2-
make
```

`make` needs the PS2DEV SDK and gsKit (`$PS2SDK`, `$GSKIT`). The build makes `MueangIsara.elf`. Run it on a PS2 or in PCSX2.

## 📁 Layout

- `src/scene3d.c` — the engine: sky and light by the hour, five valley palettes, terrain, river, bridge, shrine, plants, villagers, player, bitmap font and HUD.
- `src/story.c`, `src/story.h` — valleys, villager schedules, props, the 18 tasks and the ending text.
- `screenshots/` — frames taken from a software renderer, not from a real PS2.
- `src/world.c`, `src/world.h` — old city/era data, not used by the current build.
- `.github/workflows/build.yml` — PS2 ELF build.
