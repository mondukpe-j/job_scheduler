# Job Scheduler

Gestionnaire de tâches simulé, fait en C++17 avec Qt 6 pour le projet LAOA 2026 (ENSIIE).

On crée des tâches, on les range dans des chaînes (l'une après l'autre) ou des workflows (en même temps, avec des dépendances), on les planifie, puis on lance une simulation pour voir leur exécution : états, progression, codes de retour, journal. Rien n'est vraiment exécuté sur la machine.

Auteurs : ASSOGBA Jean-Marie, BARRO Mouhamed Lamine.

## Compiler et lancer

Il faut Qt 6 (Widgets) et CMake 3.19 ou plus.

```bash
cmake -S . -B build
cmake --build build
./build/Job_scheduler
```

Autres cibles :

```bash
cmake --build build --target doc       # documentation Doxygen (doc/html)
cmake --build build --target archive   # archive des sources (build/job_scheduler.tar.gz)
cmake --build build --target listing   # tout le code dans build/listing.txt
```

Le projet utilise CMake (recommandé par Qt 6) à la place d'un `.pro`. Un équivalent qmake est quand même fourni :

```bash
mkdir build-qmake && cd build-qmake
qmake6 ../job_scheduler.pro
make                 # puis make archive, make doc, make listing
```

Pour tester tout de suite, ouvrir `exemples/exemple.json` ou `exemples/exemple.task` avec Fichier > Ouvrir.

## Contenu du dépôt

- `header/`, `src/` : le code
- `mainwindow.ui` : l'interface
- `exemples/` : un projet d'exemple en JSON et dans notre format XML (.task)
- `docs/` : cahier des charges, manuel d'utilisation, page d'accueil de la doc
- `cmake/` : script de la cible listing
- `Doxyfile` : configuration de la doc
- `job_scheduler.pro` : équivalent qmake du `CMakeLists.txt`

Le détail des fonctionnalités est dans `docs/cahier_des_charges.txt`, et la façon de s'en servir dans `docs/manuel_utilisation.txt`.
