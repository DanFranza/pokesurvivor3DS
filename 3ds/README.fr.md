# PokéSurvivor 3DS

[Español](README.md) · [English](README.en.md) · Français

Portage natif pour Nintendo 3DS réalisé par **Dan Franza**, à partir du jeu original de JPTER78 et de ses contributeurs. Jouable en solo ou en coopération.

[Télécharger le launcher-updater](https://github.com/DanFranza/PokeSurvivor3DSUpdaterLauncher/releases/latest) pour lancer le jeu et installer ses mises à jour.

## v0.5.1 — Boss et traductions

Boss final de la poursuite rapproché du jeu web : Plaquage ciblé, salves, cadeaux, boules rebondissantes, Bâillement, passages de Cadoizo, trois charges de Roulade et Repos interrompable. Corrections des trophées, missions et annonces : traduction avant la mise en forme. Textes manquants complétés et formats numériques contrôlés. Les graphismes restent adaptés au moteur natif. Réglages Old 3DS conservés ; aucun essai sur console réelle revendiqué.

## Mise à jour v0.5.0 — menu HOME et progression

- Nouvelle [icône](assets/cia/icon.png) et [bannière](assets/cia/banner.png) bleu nuit et or pour l’installation CIA. Le titre et le crédit « Dan Franza » sont inclus dans les métadonnées HOME. L’identifiant de l’application reste inchangé pour permettre une mise à jour de l’installation existante.
- Pokémon → Détails → Maîtrise → Voir : photo à 10 000 points, titre à 25 000, cadre doré aux couleurs du type à 50 000 et aura activable à 100 000. Les photos de maîtrise disponibles sont gratuites ; les formes régionales utilisent la photo de leur espèce. Le Vestidor propose un onglet Titres et les cadres de succès se débloquent avec les seuils correspondants, sans achat. Les anciennes récompenses monétaires des succès sont conservées. Les nouveaux compteurs détaillés commencent avec cette version quand les anciennes sauvegardes ne permettent pas de les reconstituer.
- Kecleon → Renouveler CT : nouvelle sélection de huit CT pour 50 000 pièces, trois fois par jour au maximum. Confirmation avant paiement et restitution des pièces si l’écriture de la sauvegarde échoue.
- Défi hebdomadaire : sélection, graine et conditions contrôlées contre 265 cas calculés par le code officiel ; la sélection utilise les raretés officielles du défi sans modifier les raretés propres au port. Pas de maîtrise ni de progression individuelle de prestige pour le Pokémon prêté. Le classement, la tentative et la récompense restent locaux à la 3DS.
- Poursuite : cadences et nombres d’obstacles propres aux cinq premiers secteurs, murs avec passages, plaques de glace, avalanches, Voltorbe renvoyables, cachette dans les cristaux, inertie du lac, tapis roulants et rafales. Les dégâts sur le sac sont régulés avec la fenêtre de sept secondes du jeu web. Le boss garde ses trois phases avec interruptions et ondes de transition. Les dessins des obstacles et les attaques finales restent des adaptations du moteur 3DS ; cette version ne revendique pas une reproduction complète du mode web.

La mémoire standard et la fréquence Old 3DS sont conservées ; les obstacles restent limités à 24 simultanément. Les sauvegardes sont étendues sans déplacement des anciens champs. La coopération officielle à quatre, les amis et les services de tournoi restent à intégrer ; la coopération native existante est conservée. Aucun essai sur console réelle de cette mise à jour n’est revendiqué.

Le [launcher officiel du port](https://github.com/DanFranza/PokeSurvivor3DSUpdaterLauncher/releases/latest) télécharge les fichiers de `3ds/distribution` sur la branche `port-3ds-danfranza`. Les chemins CIA et 3DSX sont conservés.

## Mise à jour v0.4.0 — catalogue et services

- Vestiaire paginé : 126 apparences, 111 cadres et 63 traînées ; équipement, achats et conservation des récompenses déjà obtenues. Les noms du catalogue sont disponibles en français. Les variantes liées aux évolutions et Méga-évolutions sont conservées lorsqu’elles existent. Les traînées utilisent des particules adaptées au moteur natif.
- Photos de profil : recherche par numéro de Pokédex, choix des expressions disponibles et variante chromatique. Les images se chargent avec le Wi-Fi depuis le site officiel, puis restent en cache sur la SD pour les prochaines utilisations hors connexion.
- Compte web : import des apparences, cadres, traînées et photos possédés. Dans **Options → Compte PokéSurvivor → Services connectés**, consultation de la boîte de réception, récupération des cadeaux et saisie des codes. Le serveur officiel attribue les récompenses au compte web ; leur import vers la 3DS demande toujours une confirmation. Les parties natives ne sont pas envoyées aux classements officiels. La coopération communautaire native reste à deux joueurs, distincte des salles web.
- Boîtes locales, calendrier de l’Avent 2026, poursuite saisonnière en solo, défi hebdomadaire local, Primo-Résurgences et talents/météos des Méga-évolutions. Le calendrier et le défi local ne consomment pas les récompenses ni les tentatives du site web.
- Achats de 1 à 99 objets ou CT et achat de tous les niveaux d’amélioration restants avec le prix total avant confirmation. Corrections des compteurs saisonniers du gacha et du passage à la nouvelle semaine à l’heure de Madrid.

La cible Old 3DS reste en mode Legacy et mémoire standard, avec des ressources chargées à la demande. Les tests automatiques et la compilation passent ; aucun essai de cette version sur console réelle n’est revendiqué.

## Mise à jour gameplay v0.3.0

- 24 objets ordinaires, deux méga-gemmes, consommables et quatrième emplacement rare. Achat des objets de départ chez Kecleon (500 pièces, hors objets d’expérience), puis choix dans Pokémon → Détails → Aspect → Objet de départ, après déblocage de l’amélioration correspondante.
- Hordes d’un type, heure dorée, Goinfrex, autels, sources et récupération des cadeaux de Cadoizo pendant la période de Noël du jeu original. Les récompenses d’événement concernent les deux joueurs en coop.
- Casino Rocket en solo, à chaque troisième accès à la Sentencia : machine à sous, Voltorbe caché, course et trois épreuves pour capturer Pikachu. Le chronomètre reste en pause ; les mises utilisent les pièces de la sauvegarde 3DS. La sélection « Aspect » permet d’équiper Mewtwo Obsidienne une fois débloqué.
- Effets de talents étendus, nouvelles courbes de progression et de combat, améliorations permanentes rééquilibrées, cinq attaques bannissables. Les niveaux d’évolution restent 20 et 40.
- 32 sprites Gigamax, Amphinobi Sacha, fusions accessibles depuis leurs partenaires et choix du type Z/Téracristal. Les noms des 442 attaques et de leurs évolutions sont disponibles en français, anglais et italien.

La configuration Old 3DS est conservée : mémoire standard, effets et ennemis en nombre limité, sans mode New 3DS obligatoire. Les attaques, placements et mini-jeux sont adaptés au moteur natif et aux deux écrans ; cette version ne reproduit pas toutes les animations du navigateur. Les anciennes sauvegardes sont lues et les nouveaux champs sont ajoutés sans déplacer les anciens. Les deux consoles doivent utiliser cette même version pour jouer en coop. Les tests automatiques et la compilation ne remplacent pas un essai sur une console réelle.

## Télécharger le jeu

[Télécharger PokéSurvivor 3DS avec ses licences et crédits](distribution/pokesurvivor3ds.zip). Décompressez l’archive, puis copiez le fichier `pokesurvivor3ds.3dsx` dans le dossier `3ds` de la carte SD. Conservez les documents joints avec le jeu lorsque vous le partagez.

**Version CIA expérimentale :** [télécharger le CIA avec les licences et crédits](distribution/pokesurvivor3ds-cia.zip) ou [le fichier CIA seul](distribution/pokesurvivor3ds.cia). Installez-le avec un installateur CIA sur une console compatible. Cette version n’a pas encore été testée sur console.

## Compilation

Prérequis : devkitPro (`3ds-dev`), Node.js et Python avec Pillow.

```sh
cd 3ds
node tools/export_game.js      # données du jeu web → include/gamedata.h
node tools/export_music.js     # partitions → include/music.h
python3 tools/make_sprites.py  # sprites → romfs/gfx/ et include/spritemeta.h
python3 tools/make_modern_sprites.py # nouvelles formes et méga-évolutions
python3 tools/make_forms.py
python3 tools/make_power_sprites.py
python3 tools/make_primal_sprites.py
python3 tools/make_seasonal_sprites.py
python3 tools/make_cosmetics.py
python3 tools/export_cosmetics.py
python3 tools/make_reward_boxes.py
python3 tools/make_icons.py
python3 tools/make_vfx.py
python3 tools/make_tiles.py    # décors → romfs/gfx/ et include/tiles.h
make                           # produit pokesurvivor3ds.3dsx
```

Le répertoire `romfs/gfx/` est généré et n'est pas inclus dans Git. Pour tester le jeu, utiliser Azahar ou envoyer le fichier sur la console avec `3dslink pokesurvivor3ds.3dsx`. Sur console réelle, la musique nécessite `sdmc:/3ds/dspfirm.cdc` (DSP1) ; sans ce fichier, le jeu fonctionne sans son.

Pour produire le CIA après `make`, depuis `3ds`, utiliser :

```sh
makerom -f cia -o distribution/pokesurvivor3ds.cia -elf pokesurvivor3ds.elf -rsf tools/cia.rsf -icon pokesurvivor3ds.smdh -banner assets/cia/banner.bnr -target t
```

## Musique de partie

Depuis le menu principal, ouvre **Options**, passe à la deuxième page et touche **Musique** pour choisir une musique et en écouter un aperçu. Le choix est conservé et s’applique dans les menus et pendant les parties ; « Musique originale » rétablit la musique du jeu. Les morceaux ajoutés sont convertis en audio mono pour la 3DS : Route 101, Surf Theme, New Bark Town et Littleroot Town (Feora VGM / Yume), Pokémon League Night (Feora / Lucas Cooper) et Pallet Town. Les six pistes proviennent de Pixabay et ont leurs propres conditions : voir [leurs crédits, liens et conditions](MUSIC-LICENSE.md). Les versions fournies avec le jeu sont adaptées au format audio de la 3DS.

## Contenu

Le curseur 3D de la console active par défaut la 3D stéréoscopique sans lunettes. La seconde page des **Options** et le menu de pause permettent de la désactiver ou de la réactiver. L’effet requiert une console compatible.

- Table des 18 types, faiblesses et messages d'efficacité du jeu web.
- À chaque montée de niveau, quatre cartes sont proposées sur deux pages lisibles, en solo comme en coopération. Carte rare « Sagesse » : +15 % d’expérience pendant la partie, une seule fois.
- 176 attaques réparties entre 37 comportements, chacune avec quatre améliorations. Parmi elles, 73 attaques récentes compatibles avec le moteur 3DS, dont des attaques propres à certains Pokémon disponibles en carte à partir du niveau 10. Une attaque au niveau maximal peut évoluer si l'amélioration requise a été choisie, en solo comme en coopération.
- 1 082 entrées de Pokédex, dont des formes régionales, et 91 méga-évolutions possibles. Un Pokémon compatible peut trouver une Méga-Gemme dans un coffre, puis appuyer sur SELECT en jeu pour se transformer temporairement. Certaines espèces disposent de deux formes ; la Méga-Gemme détermine laquelle est activée.
- Ennemis aux comportements variés, boss, vagues, Pokémon chromatiques sauvages et des décors qui alternent toutes les quatre minutes. Les liquides peuvent blesser ou ralentir ; les grands coffres s'ouvrent après 3,5 secondes à proximité. Une bombe peut apparaître après une élimination et blesser les ennemis proches.
- Progression permanente, collection, gacha des neuf générations avec garantie, choix de l'attaque initiale et exclusions d'attaques. Les améliorations sont propres à chaque Pokémon.
- Sac accessible depuis le menu principal : aromates, pilules et patchs Talent, CT possédées et progression des neuf Charmes Chroma. Deux ou trois lignes par page selon le mode de lisibilité ; les objets et CT s’utilisent depuis la collection.
- Boutique de Kecleon : menthes, capsules de talent et huit CT quotidiennes parmi 92 CT. Chaque Pokémon possède une nature et un talent. Seul un sous-ensemble des effets des talents est implémenté ; les autres donnent +8 % aux attaques de leur type.
- Musiques et effets sonores synthétisés. Langues : espagnol, anglais, français, italien et portugais brésilien. La traduction française des noms de Pokémon est disponible.
- Événements : Miaouss voleur de pièces, Gromago transportant des tickets, faille avec un légendaire et Pokémon perdu à ramener à la marque verte.
- Écran inférieur : trois pages pour les attaques et les barres, l'objet et les orbes, puis la carte des environs. En solo, les orbes sont affectables à L et R. Le stick ou la croix directionnelle déplace le personnage ; X/Y/B/A sélectionnent l'attaque active ; START met en pause et permet de réorganiser les attaques.
- Après une victoire contre un légendaire dans une faille, le lien permet de fusionner des attaques pour les lancer simultanément.
- Météo : soleil, pluie, tempête de sable, neige et brouillard, avec effets selon les types et les biomes.
- **Marché noir, propre à la version 3DS :** Pokémon épiques à 50 000 pièces, légendaires à 100 000 et Mewtwo ou Mew à 500 000 ; chance de chromatique indiquée dans le jeu. Le vendeur Miaouss réagit à une apparition chromatique.
- Missions quotidiennes et hebdomadaires, trophées et récompenses. Compléter le Pokédex d'une région, légendaires compris, double le taux de chromatiques de sa bannière de 1 % à 2 %.
- Éthernatos Infinimax apparaît à 20 minutes : trois phases, quatre noyaux du bouclier, Rayon Infinimax et choix d’un pouvoir après la victoire (Méga-Évolution, Dynamax, Bracelet Z ou Téracristallisation). Le Jugement d'Arceus commence à 30 minutes ; Arceus peut être touché mais reste invincible et une plaque aléatoire détermine son type.

## Coopération et serveur communautaire

La coopération locale relie deux consoles proches par communication sans fil, sans serveur. Les deux consoles doivent utiliser la même version. Elles exécutent la même simulation et échangent leurs commandes à 30 étapes par seconde. Les cartes d'amélioration sont choisies sans interrompre la partie ; les liens mettent la partie en pause pendant le choix. Un partenaire à terre revient lors de la montée de niveau de l'autre. L'entrée dans une faille transporte les deux joueurs.

Le menu **Coop → Serveurs communautaires** accepte un pseudo, une adresse `hôte:port` et jusqu'à six favoris. Il propose des classements et la coopération en ligne à deux : création d'une salle privée avec code à six caractères, entrée par code ou recherche publique par version compatible.

Pour héberger le serveur, depuis `3ds/` :

```sh
node server/server.js [port]
```

Le port TCP par défaut est `25570`. Il faut le rendre accessible aux joueurs. Le serveur conserve les classements dans `server/ranking.json` et relaie les données de la partie. La coopération doit encore être vérifiée sur consoles réelles.

## Limitations et sauvegarde

Le cloud, les amis, les titres et profils ainsi que les succès de groupe, d'objets et d'arènes ne sont pas inclus. Le combat contre Éthernatos se déroule sur la carte courante, sans arène séparée. Les onze objets équipables du jeu web et deux Méga-Gemmes sont présents, à raison d'un objet tenu par partie.

La sauvegarde se trouve dans `sdmc:/3ds/pokesurvivor3ds.sav`.

## Effets, options et animations

- Les projectiles et les orbites utilisent les formes et palettes de la version web. Après modification de `js/entities/vfx.js` ou des attaques, `tools/make_vfx.py` régénère `romfs/gfx/vfx.t3x` et `include/vfxmeta.h`.
- Le menu **Options** propose la langue sur la première page, puis les modes « Normal » et « Lisibilité améliorée » ainsi que le choix de la musique sur la deuxième page. La lisibilité améliorée affiche deux éléments par page avec des caractères plus grands dans les menus concernés.
- Les animations d'attaque utilisent Attack, Shoot ou Charge selon l'attaque. `tools/make_acts.py` génère les fichiers `romfs/gfx/pNNNN{a,h,c}[s].t3x` et `include/actmeta.h`. En l'absence d'animation, le jeu utilise Walk.

## Test initial et Halloween

Sans sauvegarde, un test de personnalité propose le Pokémon initial. Du 30 octobre au 2 novembre selon l'horloge de la console, l'événement Halloween ajoute des cartes nocturnes, des citrouilles, des fantômes, des bonbons, une musique adaptée et une bannière de Pokémon Spectre. L'événement commencé en solo dure jusqu'à la fin de la partie et est désactivé en coopération.

Gengar sorcière remplace Arceus en fin de partie. Kecleon vend trois costumes — Gengar, Pikachu et Noctali — pour 300 bonbons chacun ; ils restent disponibles après achat. Les ressources correspondantes sont générées par `tools/make_sprites.py` ; les attaques costumées utilisent l'animation de marche.

## Réclamations relatives aux droits d’auteur

Pour toute réclamation DMCA concernant le port 3DS, contactez Dan Franza à [danfranza@proton.me](mailto:danfranza@proton.me).

### Relief 3D — 4 décembre 2026

Profondeur renforcée des Pokémon, décors, attaques, objets et météo, réglable avec le curseur 3D. [Détails et validation](STEREO.fr.md). Compilation et tests automatiques réussis ; fluidité et confort à confirmer sur console.
