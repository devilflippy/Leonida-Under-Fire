# Leonida Under Fire

*Hardcore First-Person Combat for GTA VI*

**GTA VI · Story Mode · PC · In development**

[Known issues and planned features](#known-issues-and-planned-features)

Leonida Under Fire is a first-person combat overhaul for GTA VI Story Mode. It aims to make fights more immersive and demanding while staying light on performance. Body armor should buy you time to reach cover, and repositioning should matter when you are flanked.

## Current status

This repository contains the source code of **FPS Assist 0.1.26**, the first module, made for GTA VI 1.0.2.1 with VODKA RDNA and VISE. There is no ready-to-install download yet.

- **Available in 0.1.26:** aiming in first person while another long gun is carried on your left side, except with the W-10 and Type 9.
- **Not included yet:** everything listed under [planned features](#planned-features).

## Known issues and planned features

Please check these lists before opening an [issue](https://github.com/devilflippy/Leonida-Under-Fire/issues): everything here is already known or planned.

### Known issues

These apply to version 0.1.26, the one in this repository.

- On some weapons, the iron sights are not centered when you aim in first person. *Fix in testing.*
- The optional second sling preview can make the weapon on your back flicker. It is off by default. *Fix in testing.*
- With another long gun on your left side, the W-10 and Type 9 keep the game's own aiming restriction. *Known limitation.*
- The Devver Tech DSG does not aim correctly in that same situation. It will be excluded from the left-hand fix. *Fix in testing.*
- When reloading pump-action shotguns in first person, the hand stays away from the weapon. This comes from the base game and may not be fixable.

### Planned features

No release date yet. You will be able to turn each part on or off separately.

**In development**

- **Aiming:** aligned sights with hands that follow the weapon, no artificial zoom with iron sights and non-magnifying optics, and true magnification for scopes.
- **Optics:** smaller scope overlays and reticles based on real models.
- **Names:** real weapon and optic names in the menus.
- **Settings:** an in-game page in the Kerosene menu, plus an INI file if you do not use Kerosene.
- **Animations:** cleaner weapon draw, holster and lowering in first person.

**Planned next**

- **Damage and body armor:** a vest should give you time to reach cover. Protection will depend on the armor class, and a worn vest will stop fewer bullets.
- **Ballistics:** bullet travel time, bullet drop and penetration based on caliber and material.
- **Handling:** reworked recoil and weapon sway linked to breathing and fatigue.
- **Jason and Lucia:** different combat strengths for each character, once the rest is balanced.

### Bugs and ideas

**Found a bug or have an idea?** Open an [issue](https://github.com/devilflippy/Leonida-Under-Fire/issues/new) on GitHub and include:
- your mod version and PC port (for example Vodka or Vodka Continued) with its version
- your game and VISE versions
- the weapon, its attachments and any weapon carried on your back or left side
- what you did, what happened and what you expected, with a video or screenshot if you can
- your field of view, resolution, and whether you were in first or third person
- keyboard and mouse, or controller model
- your other gameplay, weapon or control mods
- your `FPSAssist.ini`, and `vise.log` from the same session. Remove any personal paths first.

For an idea, just describe what you would like and why.

## Building

From an x64 Visual Studio command prompt, run `build.cmd` with the path to the `sdk\include` folder of VISE v0.7.0. The script runs the local tests and creates `build/FPSAssist.asi`. The game can stay closed.

Copy the module and `FPSAssist.ini` to the VISE `plugins` folder. Automatic aiming and zoom compensation require a TrueKeys 0.5.2 adapter and are disabled in this repository's configuration. If ViewMemory restores the aiming mode, turn off its **Remember aiming mode** option while testing.

## Design documents

These documents are in French and describe proposals, not features you can already use: [balance comparison V3](Equilibrage-V3.html), [ballistics notes](Balistique-V3.md) and [specifications and validation steps](DEVELOPPEMENT.md).

## License

The Leonida Under Fire code, including FPS Assist, is licensed under the [GNU General Public License, version 3 only](LICENSE) (`GPL-3.0-only`). It comes with no warranty. If you redistribute the compiled module, include the license and provide the matching source code. The [VISE](https://github.com/letilav0/VISE) SDK keeps its [MIT license](licenses/vise.txt). Unofficial project, not affiliated with Rockstar Games or Take-Two.
