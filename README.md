[README.md](https://github.com/user-attachments/files/36134991/README.md)
# Paper.io3ds-v2-# Paper.io 2 3DS (Homebrew C/citro2d Remake)

A playable, open-source Nintendo 3DS remake of **Paper.io 2** written in C using `libctru` and `citro2d`. Works on both **Old 3DS / 2DS** and **New 3DS / 2DS**.

## Folder Layout
Place the generated files into this exact directory structure on your computer:

```text
paperio2_3ds/
├── Makefile
├── include/
│   └── game.h
└── source/
    ├── main.c
    └── game.c
```

## How to Compile to `.3dsx`

1. **Install devkitPro (3DS toolchain):**
   - **Windows:** Download and run the [devkitPro Graphical Installer](https://devkitpro.org/wiki/Getting_Started) and select **3DS Development** during installation.
   - **macOS / Linux:** Install `devkitpro-pacman` and run:
     ```bash
     sudo dkp-pacman -S 3ds-dev
     ```
2. **Build the binary:**
   - Open MSYS2 (on Windows) or your terminal (macOS/Linux).
   - `cd` into your `paperio2_3ds/` folder.
   - Run:
     ```bash
     make
     ```
   - This outputs `paperio2_3ds.3dsx` and `paperio2_3ds.smdh`.

## How to Run on Your Old 3DS LL

1. Copy `paperio2_3ds.3dsx` into `/3ds/` on your 3DS SD card.
2. Put the SD card back in your 3DS and launch **Homebrew Launcher**.
3. Select **Paper.io 2 3DS** from the list.

## Features Included
- **360-degree smooth steering** using the Circle Pad, Touch Screen, D-Pad, or L/R shoulder buttons.
- **BFS Flood-Fill Territory Capture:** Loop back into your base to claim enclosed areas.
- **7 AI Bots:** Autonomous bots expand territory, turn near arena walls, and can be eliminated by cutting their trails.
- **Dual-Screen Setup:** Top screen renders the camera-tracked arena at 60 FPS via the PICA200 GPU (`citro2d`); bottom screen displays live map control percentage, kills, and an 8-player leaderboard.

A paper.io2 remake for the 3ds (all vibecoded btw :)
