# Gestionnaire de tâches (Job Scheduler)

Projet Job Scheduler réalisé par ASSOGBA Jean-Marie et BARRO Lamine.

Application Qt qui permet de construire des tâches, de les regrouper en
chaînes (exécution l'une après l'autre) ou en workflows (exécution en
parallèle avec des dépendances), de les planifier, puis de simuler leur
exécution.

## Organisation du code

**Modèle métier** (ASSOGBA Jean-Marie), sur le patron Composite :

- AbstractTache : classe de base de tous les éléments ;
- Tache : une commande à exécuter, avec Ressources, Planification et Journal ;
- TacheComposite : conteneur d'éléments, base de ChaineTaches et de Workflow ;
- ChaineTaches : exécution dans l'ordre ;
- Workflow : exécution en parallèle, réglée par des Dependance ;
- Types.h : les énumérations (états, conditions, types de planification).

**Interface, modèle Qt et services** (BARRO Lamine) :

- MainWindow : la fenêtre principale ;
- ModeleElements : le modèle Qt (QAbstractItemModel) affiché dans l'arbre ;
- FiltreTachesProxyModel : la recherche et les filtres ;
- Simulateur : la simulation de l'exécution ;
- ISerialiseur, SerialiseurXml, SerialiseurJson : l'enregistrement et le chargement.

## Documents

Le cahier des charges et le manuel d'utilisation sont dans le dossier
`docs/` du projet. Des fichiers d'exemple sont dans `exemples/`.
