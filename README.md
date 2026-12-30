# Leonida Under Fire

*Hardcore First-Person Combat for GTA VI*

Leonida Under Fire est un projet de refonte du combat en première personne pour GTA VI en mode histoire. Le gilet doit donner le temps de rejoindre un couvert, et se repositionner doit compter lorsqu’on est pris de flanc. FPS Assist est le module de visée actuel pour GTA VI 1.0.2.1 sous VODKA RDNA et VISE. La version 0.1.26 permet la visée en première personne lorsqu’une arme d’épaule occupe la main gauche. Le W-10 et le Type 9 conservent le comportement natif dans ce cas.

## Compilation

Depuis une invite de commandes Visual Studio x64, lancer `build.cmd` avec le dossier `sdk\include` de VISE v0.7.0 en argument. Le script exécute les tests locaux et produit `build/FPSAssist.asi`. Le jeu peut rester fermé.

Copier le module et `FPSAssist.ini` dans le dossier `plugins` de VISE. La visée automatique et la compensation de zoom requièrent un adaptateur TrueKeys 0.5.2 et sont désactivées dans la configuration de ce dépôt. Si ViewMemory rétablit le mode de visée, désactiver son option Remember aiming mode pour isoler les essais.

## Équilibrage

Le [comparateur V3](Equilibrage-V3.html) et la [note sur la balistique](Balistique-V3.md) décrivent des propositions de gameplay. Les valeurs sont consultables hors jeu.

## Développement

[Consulter le cahier des charges et les étapes de validation](DEVELOPPEMENT.md).

## Licence

Copyright © 2026 DevilFlippy

Le code de Leonida Under Fire, y compris FPS Assist, est distribué sous la [licence publique générale GNU, version 3 uniquement](LICENSE) (`GPL-3.0-only`). Tu peux utiliser, modifier et redistribuer le code selon les conditions de cette licence. Le logiciel est fourni sans garantie, y compris de qualité marchande ou d’adéquation à un usage particulier.

Si tu redistribues le module compilé, joins le texte de la licence et donne accès au code source correspondant selon la section 6 de la GPLv3. Pour un téléchargement, tu peux proposer les sources de la même version à côté du module.

Le SDK [VISE](https://github.com/letilav0/VISE) conserve sa [licence MIT](licenses/vise.txt). Cette licence GPL couvre le code du projet et ne confère aucun droit sur GTA VI ou les autres logiciels tiers.
