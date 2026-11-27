# Compte PokéSurvivor sur 3DS — intégration expérimentale 0.1.0

Cette intégration ajoute **Options → Compte PokéSurvivor** au port natif de Dan Franza. Elle utilise le pseudo et le mot de passe du jeu web, puis propose un aperçu et un import manuel de la progression compatible.

La branche de référence est `port-3ds-danfranza`, commit `f13d2c24f30efcb4c45758669aebe2abb5c7bd12`. Cette version est isolée sur la branche `3ds-test`. La branche `port-3ds-danfranza`, utilisée par l'updater, reste inchangée.

## Utilisation

1. Sur le jeu web, enregistrer la progression dans le cloud et fermer la partie en cours.
2. Connecter la 3DS à Internet et ouvrir **Options → Compte PokéSurvivor**.
3. Choisir **Se connecter**, saisir le **pseudo du jeu web**, puis son mot de passe. Le clavier masque le mot de passe.
4. Vérifier l'aperçu : collection, chromatiques, pièces et tickets.
5. Choisir **Importer la progression**, lire l'effet de l'import et confirmer.

Le mot de passe et le jeton de connexion ne sont pas enregistrés sur la carte SD. Il faut se reconnecter après avoir relancé le jeu ; une session expire après environ une heure. La connexion Google, l'inscription et les comptes locaux au navigateur ne sont pas pris en charge par ce premier ajout.

## Contenu de l'import

| Donnée | Traitement |
| --- | --- |
| Pokémon, chromatiques, légendaires vaincus | Union avec la collection 3DS pour les espèces reconnues |
| Améliorations permanentes | Maximum des niveaux web/3DS, limité aux plafonds natifs |
| Pièces et tickets | Remplacement par les soldes du cloud, sans addition |
| Sac et CT non utilisées | Remplacement par les quantités du cloud, plafonnées à 999 |
| CT apprises | Union des CT reconnues et compatibles, y compris les indices supérieurs à 63 |
| Nature et talent des Pokémon importés | Choix du web, ou même tirage déterministe que le web |
| Objets équipables trouvés et trois costumes Halloween compatibles | Acquis réunis ; costume porté repris quand il est renseigné |
| Attaques initiales et vétos | Reprise des identifiants disponibles sur 3DS |
| Pokémon sélectionné et usage du chromatique | Repris si le Pokémon est reconnu et possédé |
| Records et statistiques compatibles | Maximum des valeurs web/3DS |
| Compteurs de garantie gacha | Bannières 1 à 9, adaptés au plafond natif |
| Réglages, sauvegarde binaire, fonctionnalités propres à la 3DS | Conservés |

Les espèces inconnues du catalogue natif sont comptées dans l'aperçu puis ignorées. Les trophées et missions du web, profils, amis, arènes et éléments sans équivalent natif ne sont pas importés. Le compteur de garantie de la bannière Halloween n'a pas de case dédiée dans le format natif existant et n'est pas importé.

**Il s'agit d'un import web → 3DS. Les gains et achats effectués ensuite sur 3DS restent locaux. Ils ne sont pas renvoyés vers le web.** Un nouvel import remet les soldes de la 3DS à ceux du cloud ; ce n'est pas une fusion des dépenses entre appareils.

## Sauvegarde de secours

Avant chaque import, une copie complète de la progression 3DS en mémoire est écrite sous `sdmc:/3ds/pokesurvivor3ds.pre-cloud-<date-console>.bak`. Les écritures et fermetures sont vérifiées avant de publier la nouvelle sauvegarde. Un fichier de reprise temporaire protège aussi l'étape de changement de nom ; au lancement suivant, le jeu tente de restaurer cette copie si la sauvegarde active manque ou est incomplète.

Pour revenir manuellement à l'état précédant un import : fermer le jeu, conserver une copie du fichier `.sav` actuel, puis copier la sauvegarde `.bak` choisie en la nommant `pokesurvivor3ds.sav`. Ne pas conserver l'extension `.bak` pour le fichier actif.

## Compilation et tests

Les dépendances restent celles du projet : devkitARM, libctru, citro2d/citro3d et Python 3. Les sources mbedTLS 3.6.6 sont fournies et compilées automatiquement dans le dossier de construction du projet ; aucun paquet ni serveur supplémentaire n'est installé. La cible habituelle `make` génère désormais aussi la correspondance entre identifiants web et données natives :

```sh
cd 3ds
make
```

Les ressources graphiques et musicales sont celles de ton projet complet. Le CIA compilé est disponible dans les artefacts **3DS test CIA** (onglet Actions) et dans les segments versionnés du répertoire `distribution/`. Le script `python3 3ds/tools/download_test_cia.py` les réunit et vérifie le CIA sans compilation. Les anciennes éditions 3DSX du répertoire de distribution ne constituent pas cette nouvelle version de test.

Tests hors ligne, avec un compilateur C++17 et ses analyseurs mémoire :

```sh
python3 3ds/tests/run_account_tests.py
```

Les tests utilisent une sauvegarde synthétique et des réponses HTTP simulées. Ils couvrent le client de connexion lui-même, le décodage HTTP avec longueurs et transferts fragmentés, l'échappement des identifiants, les erreurs, l'expiration, l'absence d'import implicite, le format Firestore, les CT au-delà du bit 63, les sauvegardes de secours, les échecs d'écriture et la reprise après interruption.

## Validation réalisée et limites

- Compilation ARM et liaison de l'ensemble des sources natives : réussies.
- Tests d'import et de stockage, avec AddressSanitizer et UndefinedBehaviorSanitizer : réussis.
- Tests du client réel `account.cpp` avec service HTTP simulé : réussis.
- 10 000 entrées JSON malformées/aléatoires et des réponses tronquées : aucun défaut mémoire signalé.
- Concordance des natures et talents par défaut avec le module JavaScript du projet : vérifiée sur 12 cas.
- Disposition binaire de la sauvegarde : conservée ; ses déclarations sont déplacées dans `include/save_layout.h`, sans ajout de champ.

**À vérifier sur une vraie console :** compatibilité TLS/HTTPS avec les API Google, règles d'accès actuellement déployées, connexion à un véritable compte, affichage du clavier et du menu, import puis rechargement. Aucun mot de passe réel n'a été demandé ou utilisé pendant les essais.

Le fichier `pokesurvivor-3ds-2.cia` joint à la demande n'a pas pu être analysé dans cet environnement. Cette implémentation s'appuie donc sur les sources web et 3DS du dépôt, et ne prétend pas reprendre le code réseau de cet autre binaire. Son dépôt source permettra une comparaison ultérieure.

## Références techniques

- Pseudo interne, format de sauvegarde et règles de fusion : `js/core/db.js` du projet.
- Natures et talents déterministes : `js/systems/mons.js` du projet.
- [Authentification Firebase par REST](https://firebase.google.com/docs/reference/rest/auth).
- [Lecture Firestore avec un jeton utilisateur](https://firebase.google.com/docs/firestore/use-rest-api).

Le client utilise directement les points d'accès HTTPS officiels, avec TLS 1.2 fourni par mbedTLS 3.6.6. Le moteur TLS ancien du service système 3DS n'est pas utilisé pour la connexion. Les sources et la licence de mbedTLS sont incluses dans `third_party/mbedtls/`. Il ne crée ni serveur supplémentaire ni nouveau projet Firebase. Les certificats racines publics GTS R1 à R4 sont inclus ; la vérification TLS reste activée. La clé d'API publique provient du fichier de configuration déjà présent dans le dépôt. Aucune écriture dans la sauvegarde web n'est implémentée.
