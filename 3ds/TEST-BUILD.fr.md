# Version de test 3DS — compte web v0.1.1

Cette branche `3ds-test` contient les sources et le CIA expérimental de connexion au compte web.

Le CIA complet est disponible dans les artefacts du workflow **3DS test CIA**, depuis l’onglet **Actions**. L’archive téléchargée contient directement le fichier CIA prêt à installer.

Décompresser l’archive de l’artefact, puis installer le CIA avec FBI, puis ouvrir **Options → Compte PokéSurvivor**. Les ressources du jeu sont incluses. La connexion utilise le pseudo et le mot de passe du jeu web ; l'import reste manuel et crée une sauvegarde de secours sur la SD.

- Title ID : `000400000ED53100`.
- Version CIA : 3073.
- SHA-256 : `eb696be060b505cb27bb7e0d4220dda80628f8dd384467621a5ee176edbbfca9`.
- Compilation ARM, liaison, tests hors ligne et intégrité du paquet vérifiés.
- Connexion et lancement sur console physique encore à valider.

Les URL de l'updater du launcher continuent de cibler explicitement `port-3ds-danfranza`. Cette branche de test ne crée aucune release et ne modifie pas cette configuration. Ne fusionner cette version dans la branche de distribution qu'après validation.

Les anciens binaires 3DSX hérités du dépôt restent des éditions précédentes. Utiliser le CIA v0.1.1 ci-dessus pour tester la nouvelle connexion.

Les licences du projet, crédits et conditions non commerciales du dépôt s'appliquent. Voir aussi `third_party/mbedtls/LICENSE` pour la pile TLS embarquée et [les détails de l'import](ACCOUNT.fr.md).

Pour récupérer le CIA sans Actions : `python3 3ds/tools/download_test_cia.py`. Le script utilise les segments locaux, ou les télécharge depuis cette branche, puis vérifie la somme SHA-256 avant d’écrire le fichier CIA.
