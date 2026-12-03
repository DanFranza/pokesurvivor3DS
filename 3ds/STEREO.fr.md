# PokéSurvivor 3DS — relief approfondi

Améliorations du 4 décembre 2026, intégrées à la branche `port-3ds-danfranza` du port de Dan Franza.

## Résultat

- Sol incliné en profondeur, avec raccords des tuiles et ombres au sol.
- Relief selon la hauteur des Pokémon, animations d’attaque, Méga-évolutions, boss, arbres, rochers et coffres. Une légère convexité complète le profil vertical des images.
- Plans distincts pour projectiles, attaques orbitales, météores, particules, objets ramassables, textes de dégâts et météo.
- Altitude prise en compte pour Arceus et ses effets ; barres de vie attachées aux plans des personnages.
- Rayons et éclairs suivent la pente du monde. Les éclairs ont une forme identique dans les deux yeux.
- Interface, indicateurs de direction et voiles plein écran au plan de l’écran.

Le curseur 3D de la console règle progressivement l’intensité. L’option 3D existante reste disponible. Curseur à zéro : rendu des images en une seule passe, sans découpe de relief. Les règles du jeu et le format des sauvegardes sont conservés.

## Contrôles effectués

Compilation ARM du jeu réussie. Tests de géométrie exécutés sur ordinateur avec contrôle des erreurs mémoire : 1 625 vérifications réussies. Symétrie gauche/droite, absence de décalage vertical entre les yeux, intensité progressive, zoom, couverture des images découpées, restauration des plans, limites de profondeur, budget des découpes et stabilité des éclairs vérifiés.

Les ressources complètes (8 109 fichiers) proviennent du CIA local de référence ; leur inventaire a été vérifié. Les empreintes du contenu du CIA et de ses ressources sont valides.

La fluidité et le confort stéréoscopique sur une vraie 3DS restent à vérifier. Les tests sur ordinateur ne mesurent pas ces deux points.

## Notes de développement

`source/stereo.cpp` isole le rendu en relief du reste du jeu. Les disparités s’expriment en pixels physiques par œil, indépendamment du zoom. Le relief est borné à ±6 pixels par œil au maximum du curseur. Le sol utilise un cisaillement continu ; les sprites utilisent un profil vertical et de petites facettes convexes, avec 4 à 8 bandes selon l’objet.

Un plafond de 900 quads supplémentaires par œil préserve le coût des découpes. Au-delà, les sprites gardent leur image entière et le relief de hauteur. Les réserves Citro2D et de commandes sont doublées pour les deux yeux. L’ordonnancement vertical, les transparences et les valeurs de profondeur utilisées pour la superposition restent ceux du jeu.

Test reproductible depuis le dossier `3ds` :

```sh
python3 tests/stereo_run_tests.py
```
