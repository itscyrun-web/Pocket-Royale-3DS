# POCKET ROYALE: CHAOS ISLAND (Nintendo 3DS homebrew)

A small first-person 3D ray-cast adventure made for a modded Nintendo 3DS.
Explore a maze-like island, collect five glowing crystals, blast the chasing
creatures, and reach the golden exit in the southeast corner.

## Controls

- D-pad Up / Down: move forward / backward
- D-pad Left / Right: turn
- X / Y: strafe
- A: fire a pulse blast (uses one charge)
- B: reload to 12 charges
- START: restart after winning or losing

## Build the `.3dsx`

This folder is the **game source project**, not a precompiled `.3dsx`.
A devkitPro toolchain is needed to compile it. This build environment did not
have devkitARM installed, so it would be misleading to claim that a finished
binary was compiled here.

1. On a computer, install devkitPro using its official installer:
   https://devkitpro.org/wiki/Getting_Started
2. In the devkitPro installer, install the 3DS development tools, including
   devkitARM, libctru, citro3d and citro2d.
3. Extract this project folder.
4. Open a devkitPro/MSYS2 terminal, `cd` into the extracted folder, and run:
   `make`
5. The build should create `PocketRoyale.3dsx` in this folder.
6. Copy `PocketRoyale.3dsx` to the `/3ds/` folder on your 3DS SD card.
7. Launch it from the Homebrew Launcher.

## Notes

- This is an early playable prototype. It uses a ray-cast 3D view and simple
  billboard enemies/items to keep rendering practical on original 3DS hardware.
- The game is offline and does not need Wi-Fi.
- Keep a backup of your SD card before changing homebrew files.
- If the compiler reports an error, share the full error text and I can help
  fix the project.
