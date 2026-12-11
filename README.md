# game‑ps2‑ (New‑Game‑Assassin‑s‑By‑Clauss)

> Homebrew 2D nature walk for PlayStation 2, built with gsKit and the PS2SDK.

## ⚠️ Important Notice

This is a fan‑made project for personal development and testing only. **Not for sale or commercial distribution.** Not affiliated with Ubisoft.

## 🎮 What the game is

**Valley Walk** is a slow 2D side‑view exploration game. You walk through a green valley at golden hour: hills, mountains, clouds, birds, trees, flowers, a river and a wooden bridge. There are no enemies and no fighting.

Your goal is to find three viewpoint gates. When you reach all three, the mission is complete.

## 🕹️ Controls (PS2)

- D‑pad left / right or left stick: Walk
- Cross: Jump
- R1: Run
- (no other buttons are needed)

## 🎯 Goal and on‑screen text

- Top left: the game title and `VIEWPOINTS n/3`, your progress.
- Middle of the screen at the start: `VISIT 3 VIEWPOINTS`, the goal.
- Bottom: `D-PAD WALK  CROSS JUMP  R1 RUN`, the controls.
- Gold frame and `MISSION COMPLETE`: all three viewpoints found.
- Red frame and `CAUGHT BY THE RIVER`: you stood in the river too long.
- After a win or a catch, the walk starts again on its own.

The river is a soft hazard, not an enemy. Walk onto the wooden bridge. The far end of the bridge is broken, so jump the short gap. If you fall in the water, the current pulls you and you must jump out quickly. Deep water for about one second counts as caught.

## 🛠️ Build

### GitHub Actions

Push to `main` or to the `freebuff` branch, or run the `MUEANG ISARA PS2 Boot Build` workflow by hand. The workflow builds `MueangIsara.elf` in the `ps2dev/ps2dev` container and uploads it as an artifact.

### Local

```bash
git clone https://github.com/Mkookvfh/game‑ps2‑.git
cd game-ps2-
make
```

`make` needs the PS2DEV SDK and gsKit (`$PS2SDK`, `$GSKIT`). The build makes `MueangIsara.elf`. Run it on a PS2 or in PCSX2.

## 📁 Layout

- `src/scene3d.c` — the whole 2D game: sky, terrain, river, bridge, trees, player, bitmap font and HUD.
- `src/world.c`, `src/world.h` — old city/era data, not used by the current build.
- `.github/workflows/build.yml` — PS2 ELF build.
