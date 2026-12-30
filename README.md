# Leonida Under Fire

*Hardcore First-Person Combat for GTA VI*

**GTA VI · Story Mode · PC · In development**

[Known issues and planned features](#known-issues-and-planned-features) · [Français](#français)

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

---

# Français

Leonida Under Fire est une refonte du combat en première personne pour le mode histoire de GTA VI. Le but est de rendre les affrontements plus immersifs et exigeants, tout en restant léger. Le gilet doit donner le temps de rejoindre un couvert, et se repositionner doit compter lorsqu’on est pris de flanc.

## État actuel

Ce dépôt contient le code source de **FPS Assist 0.1.26**, le premier module, conçu pour GTA VI 1.0.2.1 sous VODKA RDNA et VISE. Il n’y a pas encore de version prête à installer.

- **Disponible dans la 0.1.26 :** viser en première personne quand une autre arme longue est portée à gauche, sauf avec le W-10 et le Type 9.
- **Pas encore inclus :** tout ce qui figure dans les [nouveautés prévues](#nouveautés-prévues).

## Défauts connus et nouveautés prévues

Vérifie ces listes avant d’ouvrir un [ticket (issue)](https://github.com/devilflippy/Leonida-Under-Fire/issues) : tout ce qui est ici est déjà connu ou prévu.

### Défauts connus

Ils concernent la version 0.1.26, celle de ce dépôt.

- Sur certaines armes, la mire d’origine n’est pas centrée quand tu vises en première personne. *Correction en test.*
- L’aperçu de la deuxième arme dans le dos, une option désactivée par défaut, peut la faire scintiller. *Correction en test.*
- Avec une autre arme longue portée à gauche, le W-10 et le Type 9 gardent la restriction de visée du jeu. *Limite connue.*
- La Devver Tech DSG ne vise pas correctement dans cette même situation. Elle sera exclue du correctif de la main gauche. *Correction en test.*
- Pendant le rechargement des fusils à pompe en première personne, la main reste loin de l’arme. Ce défaut vient du jeu d’origine et ne pourra peut-être pas être corrigé.

### Nouveautés prévues

Pas encore de date de sortie. Tu pourras activer ou couper chaque partie séparément.

**En développement**

- **Visée :** des mires alignées avec les mains qui suivent l’arme, aucun zoom artificiel avec la mire d’origine et les viseurs non grossissants, et le vrai grossissement des lunettes.
- **Viseurs :** des lunettes moins envahissantes à l’écran et des réticules inspirés de vrais modèles.
- **Noms :** les vrais noms des armes et des viseurs dans les menus.
- **Réglages :** une page en jeu dans le menu Kerosene, et un fichier INI si tu n’utilises pas Kerosene.
- **Animations :** des gestes plus propres pour sortir, ranger et baisser l’arme en première personne.

**Prévu ensuite**

- **Dégâts et gilets :** le gilet doit te laisser le temps de rejoindre un couvert. La protection dépendra de sa classe, et un gilet usé arrêtera moins de balles.
- **Balistique :** le temps de vol, la chute des balles et une pénétration selon le calibre et la matière.
- **Maniement :** un recul retravaillé et un balancement de l’arme lié à la respiration et à la fatigue.
- **Jason et Lucia :** des points forts différents au combat, une fois le reste équilibré.

### Bugs et idées

**Un bug ou une idée ?** Ouvre un [ticket (issue)](https://github.com/devilflippy/Leonida-Under-Fire/issues/new) sur GitHub et indique :
- la version du mod, ton portage PC (par exemple Vodka ou Vodka Continued) et sa version
- la version du jeu et celle de VISE
- l’arme, ses accessoires et toute arme portée dans le dos ou à gauche
- ce que tu as fait, ce qui s’est passé et ce que tu attendais, avec une vidéo ou une capture si possible
- ton champ de vision, ta résolution, et si tu étais en première ou en troisième personne
- clavier et souris, ou modèle de manette
- tes autres mods de jeu, d’armes ou de commandes
- ton `FPSAssist.ini` et le `vise.log` de la même partie. Retire d’abord les chemins personnels.

Pour une idée, décris simplement ce que tu aimerais et pourquoi.

## Compilation

Depuis une invite de commandes Visual Studio x64, lancer `build.cmd` avec le dossier `sdk\include` de VISE v0.7.0 en argument. Le script exécute les tests locaux et produit `build/FPSAssist.asi`. Le jeu peut rester fermé.

Copier le module et `FPSAssist.ini` dans le dossier `plugins` de VISE. La visée automatique et la compensation de zoom requièrent un adaptateur TrueKeys 0.5.2 et sont désactivées dans la configuration de ce dépôt. Si ViewMemory rétablit le mode de visée, désactiver son option Remember aiming mode pour isoler les essais.

## Documents de conception

Ils décrivent des propositions, pas des fonctions déjà utilisables : le [comparateur d’équilibrage V3](Equilibrage-V3.html), la [note sur la balistique](Balistique-V3.md), et le [cahier des charges avec les étapes de validation](DEVELOPPEMENT.md).

## Licence

Copyright © 2026 DevilFlippy

Le code de Leonida Under Fire, y compris FPS Assist, est distribué sous la [licence publique générale GNU, version 3 uniquement](LICENSE) (`GPL-3.0-only`). Tu peux utiliser, modifier et redistribuer le code selon les conditions de cette licence. Le logiciel est fourni sans garantie, y compris de qualité marchande ou d’adéquation à un usage particulier.

Si tu redistribues le module compilé, joins le texte de la licence et donne accès au code source correspondant selon la section 6 de la GPLv3. Pour un téléchargement, tu peux proposer les sources de la même version à côté du module.

Le SDK [VISE](https://github.com/letilav0/VISE) conserve sa [licence MIT](licenses/vise.txt). Cette licence GPL couvre le code du projet et ne confère aucun droit sur GTA VI ou les autres logiciels tiers.
