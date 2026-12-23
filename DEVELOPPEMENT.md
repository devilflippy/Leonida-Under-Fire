# Développement de Leonida Under Fire

## Cahier des charges

| Domaine | Résultat attendu |
|---|---|
| Visée | Rétablir la visée FPS sans modifier l’inventaire. Conserver la restriction native du W-10 et du Type 9 lorsque la main gauche est occupée. Corriger l’alignement par arme, variante et accessoire vérifiés. |
| Survie et couvert | Mesurer les impacts reçus et les PV perdus avec et sans gilet. À découvert, le gilet doit donner une chance de décrocher. Le couvert, le repli et le repositionnement doivent rester des moyens efficaces de survivre. |
| Performance | Garder le module léger. Comparer les temps d’image et le coût CPU dans Bench. Compiler les instruments de mesure séparément de la version distribuée. |
| Armes à balle unique | Distinguer dispersion au jugé, précision au viseur et recul. La crosse et la poignée stabilisent le tir au jugé. Le canon et les pièces mécaniques règlent la précision intrinsèque. |
| Chevrotine | Mesurer séparément le déplacement du centre et le diamètre de la gerbe. La crosse et la poignée influencent le premier. Le canon et le choke influencent le second. Ajouter la balle unique dans un futur module de munitions. |
| Accessoires | Réserver la portée et la précision intrinsèque au canon et aux pièces mécaniques. Le frein de bouche agit sur le recul. Le silencieux fait exception pour équilibrer la discrétion du jeu. Viser les effets totaux sans cumuler deux fois les effets natifs. |
| Armure | En V3, le FF-50 traverse le gilet. Le 7,62 × 51 et le FF-SR en .338 doublent les dégâts appliqués au gilet. Le reste du tir atteint les PV au taux normal. |
| Balistique | Mesurer le temps de vol, la perte de PV et les marques d’impact séparément. Évaluer un plafond commun de 2 000 m dans Bench. La note de portée doit représenter l’efficacité du tir et sa courbe de dégâts. |

## Valider une modification

1. Compiler avec les instructions du README. Lancer les tests locaux sans démarrer le jeu.
2. En jeu, tester en mode histoire sur le profil Bench. Identifier la version du jeu, de VISE et les autres mods actifs.
3. Pour les viseurs, relever le modèle, la variante et les pièces avant de corriger. Contrôler ensuite le retour à la visée épaulée et les changements d’arme.
4. Pour l’équilibrage, commencer par la Duke 556 nue, avec silencieux et avec frein de bouche. Mesurer premier tir, rafale et PV perdus. Consulter le [protocole de balistique](Balistique-V3.md).
5. Comparer les performances sur une scène identique et plusieurs passages. Exclure les mesures de diagnostic de la version distribuée.

La version 0.1.26 contient le correctif de visée. Le [tableau V3](Equilibrage-V3.html) et le cahier des charges décrivent la suite du développement.
