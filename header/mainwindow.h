#ifndef MAINWINDOW_H
#define MAINWINDOW_H

/**
 * @file mainwindow.h
 * @brief Fenêtre principale : menus, arbre, visualisation, panneau de propriétés et pilotage de la simulation.
 * @author BARRO Lamine
 */

#include <QMainWindow>
#include <QPoint>
#include "filtretachesproxymodel.h"
#include <QGraphicsScene>
#include <QUndoStack>
#include <QTranslator>
#include "journal.h"
#include "modeleelements.h"
#include "workflow.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class AbstractTache;
class FiltreElementsProxyModel;
class ISerialiseur;
class ModeleElements;
class ProgressionDelegate;
class Simulateur;

/**
 * @class MainWindow
 * @brief Fenêtre principale coordonnant le modèle, les vues (arbre et graphe), les propriétés et le simulateur.
 *
 * Gère les actions des menus et barres d'outils, l'import/export JSON et XML (.task), le filtrage
 * multi-critères, le dessin du graphe de workflows/chaînes dans une QGraphicsScene, l'édition
 * des propriétés/dépendances et la persistance des préférences utilisateur via QSettings.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /**
     * @brief Construit la fenêtre principale, initialise les vues, validateurs, connexions et préférences.
     * @param parent Widget parent éventuel.
     */
    explicit MainWindow(QWidget *parent = nullptr);

    /**
     * @brief Destructeur libérant l'interface générée par Qt Designer (ui).
     */
    ~MainWindow() override;

private slots:
    /** @brief Crée un nouveau projet vide après confirmation éventuelle et arrêt de la simulation. */
    void onActionNouveauTriggered();

    /** @brief Ouvre un projet existant (.task ou .json) via une boîte de dialogue et recharge le modèle. */
    void onActionOuvrirTriggered();

    /** @brief Enregistre le projet courant (ou demande un chemin et un format s'il n'a pas encore été enregistré). */
    void onActionEnregistrerTriggered();

    /** @brief Exporte le modèle courant au format JSON via SerialiseurJson. */
    void onActionExporterJSONTriggered();

    /** @brief Exporte le modèle courant au format XML (.task) via SerialiseurXml. */
    void onActionExporterXMLTriggered();

    /** @brief Confirme l'abandon des modifications, arrête la simulation, sauve les préférences et ferme la fenêtre. */
    void onActionQuitterTriggered();

    /** @brief Annule la dernière commande de la pile m_pileAnnulation et rafraîchit l'interface. */
    void onActionAnnulerTriggered();

    /** @brief Rétablit la commande précédemment annulée dans m_pileAnnulation et rafraîchit l'interface. */
    void onActionRetablirTriggered();

    /** @brief Supprime l'élément sélectionné (et ses sous-éléments) après confirmation de l'utilisateur. */
    void onActionSupprimerTriggered();

    /** @brief Déclenche l'édition directe du titre de l'élément courant dans le QTreeView. */
    void onActionRenommerTriggered();

    /** @brief Crée et insère une nouvelle Tache avec un titre unique dans le conteneur courant ou à la racine. */
    void onActionNouvelleTacheTriggered();

    /** @brief Crée et insère une nouvelle ChaineTaches avec un titre unique dans le conteneur courant ou à la racine. */
    void onActionNouvelleChaineTriggered();

    /** @brief Crée et insère un nouveau Workflow avec un titre unique dans le conteneur courant ou à la racine. */
    void onActionNouveauWorkflowTriggered();

    /** @brief Démarre la simulation après avoir vérifié la présence d'éléments et l'absence de cycle. */
    void onActionDemarrerTriggered();

    /** @brief Met la simulation en pause et actualise l'interface. */
    void onActionSuspendreTriggered();

    /** @brief Reprend une simulation en pause après vérification de l'absence de cycle. */
    void onActionReprendreTriggered();

    /** @brief Arrête la simulation, réinitialise les éléments et rafraîchit l'affichage. */
    void onActionArreterTriggered();

    /** @brief Ouvre la documentation Doxygen HTML si disponible, sinon affiche une aide rapide intégrée. */
    void onActionDocumentationTriggered();

    /** @brief Affiche la boîte de dialogue « À propos » présentant l'application, ses auteurs et la version de Qt. */
    void onActionAProposTriggered();

    /**
     * @brief Slot associé à l'action d'affichage du panneau de navigation (visibilité pilotée par mainwindow.ui).
     * @param checked Nouvel état coché de l'action.
     */
    void onActionAfficherNavigationTriggered(bool checked);

    /**
     * @brief Slot associé à l'action d'affichage du panneau de visualisation (visibilité pilotée par mainwindow.ui).
     * @param checked Nouvel état coché de l'action.
     */
    void onActionAfficherVisualisationTriggered(bool checked);

    /**
     * @brief Slot associé à l'action d'affichage du panneau de propriétés (visibilité pilotée par mainwindow.ui).
     * @param checked Nouvel état coché de l'action.
     */
    void onActionAfficherProprietesTriggered(bool checked);

    /**
     * @brief Slot associé à l'action d'affichage de la barre d'outils (visibilité pilotée par mainwindow.ui).
     * @param checked Nouvel état coché de l'action.
     */
    void onActionAfficherBarreOutilsTriggered(bool checked);

    // Navigation & Visualisation

    /**
     * @brief Synchronise m_elementSelectionne, le panneau Propriétés, les dépendances et le graphe lors d'un changement de sélection.
     * @param courant Nouvel index courant dans le proxy.
     * @param precedent Ancien index courant (inutilisé).
     */
    void onSelectionChangee(const QModelIndex& courant, const QModelIndex& precedent);

    /**
     * @brief Applique le filtre textuel sur le proxy de navigation et déplie l'arbre si un motif est saisi.
     * @param texte Texte saisi dans la barre de recherche.
     */
    void onRechercheModifiee(const QString& texte);

    /** @brief Applique un zoom avant (facteur x1.2, borné à 400 %) sur la vue graphique. */
    void onZoomIn();

    /** @brief Applique un zoom arrière (facteur /1.2, borné à 25 %) sur la vue graphique. */
    void onZoomOut();

    /** @brief Réinitialise le facteur de zoom de la vue graphique à 100 %. */
    void onZoomReset();

    // Panneau Propriétés

    /** @brief Répercute les modifications de l'onglet Général (titre unique, description, état, échéance, commande, durée) dans le modèle. */
    void onProprietesGeneralesModifiees();

    /** @brief Répercute les modifications de l'onglet Planification (type, date de début, fréquence) et recalcule la prochaine exécution. */
    void onPlanificationModifiee();

    /** @brief Répercute les modifications de l'onglet Ressources (machines, cœurs, temps maximal) pour une tâche sélectionnée. */
    void onRessourcesModifiees();

    /** @brief Vide le journal d'exécution de la tâche actuellement sélectionnée. */
    void onEffacerJournal();

    // Modèle & Simulateur

    /** @brief Marque le projet comme modifié, vérifie la validité de la sélection et rafraîchit toutes les vues. */
    void onModeleModifie();

    /**
     * @brief Affiche un avertissement dans la barre d'état et une boîte de dialogue lorsqu'un cycle est détecté.
     * @param message Message descriptif du cycle.
     */
    void onCycleDetecte(const QString& message);

    /** @brief Rafraîchit globalement les propriétés, la visualisation graphique, les actions et la barre d'état. */
    void onSimulationMiseAJour();

    /**
     * @brief Met à jour la prochaine date d'exécution affichée et l'horloge dans la barre d'état.
     * @param nouveauTemps Nouvel horodatage émis par le simulateur.
     */
    void onTempsSimuleModifie(const QDateTime& nouveauTemps);

    /**
     * @brief Verrouille ou déverrouille les contrôles d'édition selon que la simulation est active ou non.
     * @param actif true si la simulation est en cours, false sinon.
     */
    void onEtatSimulateurModifie(bool actif);

    /**
     * @brief Affiche une erreur bloquante lorsque le simulateur s'arrête par manque de ressources.
     * @param message Description de l'insuffisance de ressources détectée.
     */
    void onRessourcesInsuffisantes(const QString& message);

    /**
     * @brief Notifie le modèle et synchronise les propriétés et le graphe pour un élément mis à jour par le simulateur.
     * @param element Élément modifié durant la simulation.
     */
    void onElementMisAJour(AbstractTache* element);

    /**
     * @brief Ajoute en direct une nouvelle ligne dans le tableau de journal si la tâche concernée est sélectionnée.
     * @param idTache Identifiant UUID de la tâche journalisée.
     * @param entree Nouvelle entrée horodatée.
     */
    void onJournalMisAJour(const QString& idTache, const EntreeJournal& entree);

    /** @brief Décoche tous les filtres du menu, vide la barre de recherche et réinitialise m_proxyFiltre. */
    void onReinitialiserFiltres();

    /** @brief Collecte les filtres cochés dans m_menuFiltre et les applique à m_proxyFiltre. */
    void onFiltresModifies();

    /** @brief Ajoute une dépendance dans le workflow courant après contrôle d'auto-dépendance, de doublon et de cycle. */
    void onAjouterDependance();

    /** @brief Supprime la dépendance sélectionnée dans le tableau du panneau Dépendances. */
    void onSupprimerDependance();

    /**
     * @brief Slot relié au signal triggered() de toolButtonFiltre (les filtres sont traités individuellement par onFiltresModifies()).
     * @param arg1 Action déclenchée.
     */
    void onToolButtonFiltreTriggered(QAction *arg1);

    /** @brief Double la vitesse de la simulation jusqu'à la borne maximale autorisée (VITESSE_MAX). */
    void onActionAccelererTriggered();

    /** @brief Divise par deux la vitesse de la simulation jusqu'à la borne minimale autorisée (VITESSE_MIN). */
    void onActionRalentirTriggered();

private:
    Ui::MainWindow *ui; /**< Interface utilisateur générée depuis mainwindow.ui. */

    ModeleElements* m_modele = nullptr;               /**< Modèle hiérarchique principal détenant les éléments. */
    FiltreTachesProxyModel* m_proxyFiltre = nullptr;  /**< Proxy de filtrage et de tri attaché au QTreeView. */
    QGraphicsScene* m_sceneVisualisation = nullptr;   /**< Scène graphique affichant l'arborescence et les dépendances. */
    Simulateur* m_simulateur = nullptr;               /**< Moteur de simulation temporelle lié à m_modele. */
    QUndoStack* m_pileAnnulation = nullptr;           /**< Pile d'annulation/rétablissement des commandes d'édition. */

    AbstractTache* m_elementSelectionne = nullptr; /**< Pointeur non-propriétaire vers l'élément actuellement sélectionné. */
    QString m_cheminFichierCourant;                /**< Chemin du fichier projet ouvert ou enregistré (vide si nouveau). */
    bool m_estModifie = false;                     /**< Indique si le projet comporte des modifications non sauvegardées. */
    bool m_blocageSignauxProprietes = false;       /**< Drapeau empêchant la réentrance lors du remplissage des champs Propriétés. */
    double m_facteurZoom = 1.0;                    /**< Facteur d'échelle courant du QGraphicsView (1.0 = 100 %). */

    QMenu* m_menuFiltre = nullptr;      /**< Menu déroulant de filtres multi-critères attaché à toolButtonFiltre. */
    QList<QAction*> m_actionsType;      /**< Actions cochables de filtrage par type d'élément. */
    QList<QAction*> m_actionsEtat;      /**< Actions cochables de filtrage par état. */
    QAction* m_actionEnRetard = nullptr; /**< Action cochable filtrant uniquement les éléments en retard. */

    QPoint m_posClicVisu;         /**< Position du curseur à l'appui gauche dans la vue graphique (détection de drag). */
    bool m_clicVisuEnCours = false; /**< Indique qu'un clic gauche est en cours sur le viewport de la vue graphique. */

    /**
     * @brief Retourne le Workflow concerné par la sélection courante (l'élément lui-même ou son parent direct).
     * @return Pointeur vers le Workflow actif, ou nullptr si la sélection n'appartient pas à un Workflow.
     */
    Workflow* workflowCourant() const;

    /** @brief Configure les listes déroulantes, la table et les connexions de l'onglet Dépendances. */
    void initialiserPanneauDependances();

    /** @brief Met à jour les choix disponibles et la liste des dépendances affichées pour le Workflow courant. */
    void mettreAJourPanneauDependances();

    /** @brief Initialise le proxy, le QTreeView, la QGraphicsScene, la table de journal, le splitter et les filtres d'événements. */
    void initialiserVues();

    /** @brief Connecte l'ensemble des actions, widgets de propriétés, signaux du modèle et signaux du simulateur. */
    void initialiserConnexions();

    /** @brief Pose les validateurs QRegularExpressionValidator et limites de saisie sur les champs texte. */
    void initialiserValidateurs();

    /** @brief Restaure la géométrie, l'état des panneaux, l'onglet actif et le zoom depuis QSettings. */
    void chargerPreferences();

    /** @brief Sauvegarde la géométrie, l'état des panneaux, l'onglet actif et le zoom dans QSettings. */
    void sauvegarderPreferences();

    /**
     * @brief Remplit les onglets du panneau Propriétés à partir d'un élément (ou les réinitialise/désactive si nullptr).
     * @param element Élément à afficher, ou nullptr en l'absence de sélection.
     */
    void afficherProprietes(AbstractTache* element);

    /**
     * @brief Repeuple le tableau de journal à partir des entrées de l'élément s'il s'agit d'une Tache.
     * @param element Élément sélectionné (ou nullptr).
     */
    void rafraichirJournal(const AbstractTache* element);

    /** @brief Redessine intégralement les nœuds, barres de progression, liens hiérarchiques, chaînes et flèches de dépendances. */
    void rafraichirVisualisation();

    /** @brief Active ou désactive chaque QAction des menus et de la barre d'outils selon le contexte courant. */
    void mettreAJourActions();

    /** @brief Met à jour le message permanent de la barre d'état (projet, nombre d'éléments, horloge simulée, zoom). */
    void mettreAJourBarreEtat();

    /**
     * @brief Propose d'enregistrer, ignorer ou annuler si le projet comporte des modifications non sauvegardées.
     * @return true si l'opération demandée peut se poursuivre, false si l'utilisateur a annulé.
     */
    bool confirmerAbandonModifications();

    /**
     * @brief Convertit l'index courant du QTreeView (proxy) en index du modèle source ModeleElements.
     * @return QModelIndex dans m_modele, ou index invalide si aucune sélection.
     */
    QModelIndex indexSourceCourant() const;

    /** @brief Construit le menu déroulant de filtres (Type, État, En retard, Réinitialiser) et l'attache à toolButtonFiltre. */
    void initialiserMenuFiltre();

    /** @brief Met à jour le libellé de toolButtonFiltre avec le nombre de filtres actifs. */
    void mettreAJourBoutonFiltre();

    /**
     * @brief Génère un titre numéroté non encore présent dans le modèle à partir d'un préfixe donné.
     * @param prefixe Préfixe de base (ex. "Nouvelle tâche").
     * @return Titre unique sous la forme "<prefixe> <numéro>".
     */
    QString genererTitreUnique(const QString& prefixe) const;

    /**
     * @brief Intercepte les clics souris sur les viewports de l'arbre et du graphe.
     *
     * Gère la désélection complète lors d'un clic dans le vide et la sélection directe d'un élément
     * par clic sur sa boîte graphique (en distinguant un clic d'un glisser-déplacer ScrollHandDrag).
     * @param obj Objet observé.
     * @param event Événement intercepté.
     * @return Résultat de QMainWindow::eventFilter().
     */
    bool eventFilter(QObject* obj, QEvent* event) override;

    /** @brief Efface la sélection courante et l'index actif de l'arbre afin que les prochains ajouts se fassent à la racine. */
    void deselectionnerTout();

    /**
     * @brief Sélectionne un élément donné dans l'arbre (en dépliant ses parents) et synchronise toute l'interface.
     * @param element Élément métier à sélectionner (désélectionne tout si nullptr).
     */
    void selectionnerElement(AbstractTache* element);

    /**
     * @brief Ouvre une boîte de dialogue demandant le nombre de machines et de cœurs par machine.
     * @param nbMachines Valeur initiale et résultat du nombre de machines.
     * @param coeursParMachine Valeur initiale et résultat du nombre de cœurs par machine.
     * @return true si l'utilisateur a validé, false s'il a annulé.
     */
    bool demanderRessourcesSimulation(int& nbMachines, int& coeursParMachine);
};

#endif // MAINWINDOW_H