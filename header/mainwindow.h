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

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onActionNouveauTriggered();

    void onActionOuvrirTriggered();

    void onActionEnregistrerTriggered();

    void onActionExporterJSONTriggered();

    void onActionExporterXMLTriggered();

    void onActionQuitterTriggered();

    void onActionAnnulerTriggered();

    void onActionRetablirTriggered();

    void onActionSupprimerTriggered();

    void onActionRenommerTriggered();

    void onActionNouvelleTacheTriggered();

    void onActionNouvelleChaineTriggered();

    void onActionNouveauWorkflowTriggered();

    void onActionDemarrerTriggered();

    void onActionSuspendreTriggered();

    void onActionReprendreTriggered();

    void onActionArreterTriggered();

    void onActionDocumentationTriggered();

    void onActionAProposTriggered();

    void onActionAfficherNavigationTriggered(bool checked);

    void onActionAfficherVisualisationTriggered(bool checked);

    void onActionAfficherProprietesTriggered(bool checked);

    void onActionAfficherBarreOutilsTriggered(bool checked);

    // Navigation & Visualisation
    void onSelectionChangee(const QModelIndex& courant, const QModelIndex& precedent);
    void onRechercheModifiee(const QString& texte);
    void onZoomIn();
    void onZoomOut();
    void onZoomReset();

    // Panneau Propriétés
    void onProprietesGeneralesModifiees();
    void onPlanificationModifiee();
    void onRessourcesModifiees();
    void onEffacerJournal();

    // Modèle & Simulateur
    void onModeleModifie();
    void onCycleDetecte(const QString& message);
    void onSimulationMiseAJour();
    void onTempsSimuleModifie(const QDateTime& nouveauTemps);
    void onEtatSimulateurModifie(bool actif);
    void onElementMisAJour(AbstractTache* element);
    void onJournalMisAJour(const QString& idTache, const EntreeJournal& entree);

    void onReinitialiserFiltres();
    void onFiltresModifies();

    void onAjouterDependance();
    void onSupprimerDependance();

    void onToolButtonFiltreTriggered(QAction *arg1);

    void onActionAccelererTriggered();
    void onActionRalentirTriggered();

private:
    Ui::MainWindow *ui;

    ModeleElements* m_modele = nullptr;
    FiltreTachesProxyModel* m_proxyFiltre = nullptr;
    QGraphicsScene* m_sceneVisualisation = nullptr;
    Simulateur* m_simulateur = nullptr;
    QUndoStack* m_pileAnnulation = nullptr;

    AbstractTache* m_elementSelectionne = nullptr;
    QString m_cheminFichierCourant;
    bool m_estModifie = false;
    bool m_blocageSignauxProprietes = false;
    double m_facteurZoom = 1.0;

    QMenu* m_menuFiltre = nullptr;
    QList<QAction*> m_actionsType;
    QList<QAction*> m_actionsEtat;
    QAction* m_actionEnRetard = nullptr;

    QPoint m_posClicVisu;
    bool m_clicVisuEnCours = false;

    Workflow* workflowCourant() const;
    void initialiserPanneauDependances();
    void mettreAJourPanneauDependances();

    void initialiserVues();
    void initialiserConnexions();
    void initialiserValidateurs();
    void chargerPreferences();
    void sauvegarderPreferences();

    void afficherProprietes(AbstractTache* element);
    void rafraichirJournal(const AbstractTache* element);
    void rafraichirVisualisation();
    void mettreAJourActions();
    void mettreAJourBarreEtat();
    bool confirmerAbandonModifications();
    QModelIndex indexSourceCourant() const;

    void initialiserMenuFiltre();
    void mettreAJourBoutonFiltre();

    QString genererTitreUnique(const QString& prefixe) const;
    bool eventFilter(QObject* obj, QEvent* event) override;
    void deselectionnerTout();
    void selectionnerElement(AbstractTache* element);
};
#endif // MAINWINDOW_H
