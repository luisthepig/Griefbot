# GriefBot, compiler et utiliser le bot

## 1. Préparer l'ordinateur (une seule fois)

1. Installer **Visual Studio 2022** (Community, gratuit) avec la charge de travail « Développement Desktop en C++ ».
2. Installer **CMake** et **Git**.
3. Installer le **Geode CLI** (voir docs.geode-sdk.org, rubrique Getting Started).
4. Dans un terminal, lancer
   ```
   geode sdk install
   geode sdk install-binaries
   ```

## 2. Créer le projet

1. Dans un terminal, lancer `geode new` et répondre aux questions (nom du mod `GriefBot`, identifiant par exemple `toi.griefbot`).
   Cette commande crée un projet déjà réglé pour ta version de Geode et de Geometry Dash.
2. Remplacer le fichier `src/main.cpp` du projet par celui fourni.

## 3. Compiler

Dans le dossier du projet
```
geode build
```
Le fichier `.geode` est créé et copié automatiquement dans les mods du jeu.

## 4. Utiliser le bot

1. Désactiver les autres bots et le mod Click Between Frames s'ils sont installés.
2. Ouvrir Grief, faire pause et cliquer sur **REC**.
3. Passer en **mode practice** et jouer le niveau. À chaque mort, les clics ratés sont effacés automatiquement.
4. Arrivé à 100 %, la macro est sauvegardée toute seule (ou cliquer sur **STOP** dans le menu pause).
5. Faire pause, cliquer sur **PLAY**, quitter le mode practice et recommencer le niveau. Le bot rejoue les clics.

## 5. Si le bot meurt en lecture

Modifier `FRAME_OFFSET` en haut de `main.cpp` (essayer -1 puis 1), recompiler et relancer.

Les macros sont rangées dans le dossier de sauvegarde du mod, sous `macros/<ID du niveau>.txt`.
