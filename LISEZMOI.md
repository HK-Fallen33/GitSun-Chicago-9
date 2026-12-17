# GitSun Chicago 9 (v0.1)

Simulation d'ampli à tubes inspirée d'un ampli de 1949 : 6SN7 (2 triodes) -> transfo inter-étage -> 2x 6V6 push-pull -> transfo de sortie, alimentation 5Y3 (sag).

## Obtenir le plugin Windows sans rien installer
1. Crée un compte gratuit sur github.com.
2. Nouveau dépôt (New repository), nom : `chicago9`.
3. "uploading an existing file" : glisse tout le contenu de ce dossier (y compris le dossier `.github`).
4. Onglet **Actions** : le build démarre tout seul (5 à 10 min).
5. Quand il est vert, ouvre-le et télécharge **GitSun-Chicago9-Windows** (en bas, section Artifacts).
6. Copie le dossier `GitSun Chicago 9.vst3` dans `C:\Program Files\Common Files\VST3`.
   Le `.exe` (Standalone) permet de tester sans DAW.

Si le build est rouge : copie l'erreur et envoie-la moi.

## Réglages
- Input : niveau d'entrée (guitare)
- Volume : le seul potard de l'ampli d'origine
- Sag : affaissement de l'alimentation
- Master : niveau de sortie
- Cab Sim : haut-parleur simplifié (à remplacer par des IR)

Interface dessinée en code : toile crème, plaque corail à fentes, panneau noir de commandes.

Baisse le volume de ton casque avant le premier essai.
