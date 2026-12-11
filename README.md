# game‑ps2‑ (New‑Game‑Assassin‑s‑By‑Clauss)
> Fan‑made Assassin’s Creed prototype (Logic test build for Termux / GitHub Actions, future port to PS2)

## ⚠️ Important Notice
This is a fan‑made project for personal development and testing only. **Not for sale or commercial distribution.** Not affiliated with Ubisoft.

## 🎮 Features (Prototype)
✅ Player state system (Idle / Walk / Run / Crouch / Climb / Look around)
✅ Silent‑kill finishers
‑ Finisher 1: Back silent kill
‑ Finisher 2: Back fast kill
‑ Finisher 3: Side kill
‑ Finisher 4: Grass hidden kill
✅ Guard NPC alert system (0 = Calm / 1 = Suspicious / 2 = Chase)

## 🕹️ Controls (PS2)
- D-pad / left stick: Move
- Right stick: Turn camera
- R1: Run
- Cross: Jump
- Triangle: Climb / grab ledge
- Square: Silent kill (close range, from behind a guard)
- SELECT: Next city
- START: Next historical era

Guards patrol the streets. A yellow marker means a guard is suspicious. A red marker means the guard is chasing you. Guards turn red when they chase.

## 🎯 Mission
Remove all 6 guards with silent kills. Walk up behind a guard and press Square.

- Top-left squares: one per guard. They turn green after each kill.
- Top bar: your detection. It rises while a guard sees you and turns red when he chases.
- Yellow beam: points to the nearest guard.
- A chasing guard that reaches you catches you. The screen gets a red frame and the mission restarts.
- When all guards are down the screen gets a gold frame, then a new mission starts.

A failed or finished mission restarts on its own. You start again at the city entrance.

## 🛠️ Build
### Local (Termux Android)
```bash
pkg update
pkg upgrade
pkg install gcc make git
git clone https://github.com/Mkookvfh/game‑ps2‑.git
cd game‑ps2‑
make
```

`make` needs the PS2DEV SDK and gsKit (`$PS2SDK`, `$GSKIT`). The build makes `MueangIsara.elf`. Run it on a PS2 or in PCSX2.
