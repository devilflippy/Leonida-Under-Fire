# Balistique et portée · préparation des essais

## Ce que l’on veut mesurer

- **Temps de vol**. Intervalle entre le départ du tir et le changement de PV, mesuré au rythme du jeu.
- **Portée maximale**. Dernière distance à laquelle le tir produit un effet sur une cible.
- **Portée effective**. Distance à laquelle le tir au viseur inflige encore en moyenne 50 % de ses dégâts de près sur une cible de taille fixe et sans armure.
- **Affichage des impacts**. Relevé indépendant de la collision et des dégâts.

## Valeurs à relever

| Arme témoin | Champ Speed d’origine | Plafond configuré |
|---|---:|---:|
| Duke 556 | 720 | 250 m |
| VF5 et VF5C | 540 | 250 m |
| Moreland 850 | 200 | 80 m |
| Fairview FF-50 | 860 | 2 000 m |

GTA VI Explorer interprète Speed en m/s. La conversion et l’effet du champ restent à vérifier. Les valeurs d’origine sont des données de GTA VI 1.0.2.1. La cible V3 pourra prendre les équivalents réels comme inspiration générale, avec plusieurs profils selon la munition et le format du canon. On fixera les cibles après avoir vérifié que la stat commande le temps de vol. La chevrotine et la future balle unique auront des profils séparés.

## Pistes pour modifier la vitesse

1. **Données natives sur la copie Bench.** Identifier quelle définition porte Speed et si le jeu charge une surcharge de ce type de données. Si c’est le cas, essayer une modification au chargement, compatible avec une distribution indépendante de VISE. Confirmer que le champ est effectivement relu et qu’aucune arme partageant la définition n’est modifiée par accident.
2. **Arme de test via VISE.** L’API vise.weapon.register permet de cloner certaines armes. Vérifier si elle expose Speed ou se limite à l’enregistrement du clone. Garder VISE comme outil éventuel de mesure, même si les données finales se chargent autrement.
3. **Module natif local.** Si les deux pistes précédentes ne permettent pas de modifier Speed, étudier une modification ciblée de la définition au chargement sur la version 1.0.2.1. Le champ d’écriture et son effet n’ont pas été validés. Tester uniquement sur la copie Bench.

## Formule de dégâts proposée

Une courbe par munition avec trois paramètres en plus des dégâts initiaux D₀.

| Paramètre | Rôle |
|---|---|
| A | Distance où la perte commence |
| B | Distance où la perte atteint son plancher, supérieure à A |
| p | Part minimale des dégâts conservée, comprise entre 0 et 1 |

Entre A et B, interpoler les dégâts. On peut calculer le multiplicateur une fois à la collision ou laisser le moteur le faire si ses paramètres couvrent la même courbe.

    t = clamp((distance - A) / (B - A), 0, 1)
    D = D₀ × [1 - (1 - p) × t]

Exemple de jeu avec D₀ = 40, A = 90 m, B = 240 m et p = 0,25. Le tir inflige 40 jusqu’à 90 m, 25 à 165 m et 10 à 240 m tant que le moteur autorise l’impact.

La portée effective affichée sera mesurée ou estimée séparément. Pour la chevrotine, compter les plombs qui touchent et comparer les dégâts moyens d’une cartouche. La largeur de la gerbe fait déjà décroître la proportion de plombs qui touchent. Régler la perte par plomb avec cette interaction en tête.

Si Speed influe sur le temps de vol, on peut d’abord garder une vitesse propre à la munition et une courbe de dégâts indépendante. Une vitesse qui diminue pendant le vol ne mérite une seconde itération que si le moteur peut la prendre en charge et que l’essai montre un gain perceptible.

## Premier essai dans Bench

1. Duke 556 nue, cible fixe sans gilet, deux distances sous 250 m. Mesurer plusieurs tirs séparés. Enregistrer l’instant du tir, la perte de PV et la présence de la marque.
2. Garder la même arme, la même cible et les mêmes distances. Si Speed devient modifiable, faire un essai avec un écart volontairement marqué. Si seuls les effets visuels changent, garder le champ hors de la V3 et poursuivre sur les dégâts par distance.
3. Tester le plafond de la Duke indépendamment, d’abord à 250 m, puis à 2 000 m. Comparer les pertes de PV juste en dessous et juste au-dessus de 250 m.
4. Essayer la courbe au voisinage de A et de B. Vérifier le résultat avant de passer au VF5C, au Moreland 850 et au FF-50.

Les mesures et journaux doivent rester dans Bench. Pour la version finale, privilégier les réglages chargés une fois, ou un calcul déclenché à chaque impact si le moteur n’offre pas la courbe voulue.

## Sources

- [Champs balistiques de GTA VI 1.0.2.1](https://six.mics.dev/weapons/ballistics)
- [Portées configurées des armes](https://six.mics.dev/weapons/stats)
- [Changelog VISE, enregistrement d’armes](https://github.com/letilav0/vise/blob/main/CHANGELOG.md)
- [Tableau d’équilibrage V3](Equilibrage-V3.html)
