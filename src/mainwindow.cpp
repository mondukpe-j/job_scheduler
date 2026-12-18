/**
 * @file mainwindow.cpp
 * @brief Implémentation de la fenêtre principale (MainWindow).
 * @author BARRO Lamine
 */

#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "abstracttache.h"
#include "chainetaches.h"
#include "modeleelements.h"
#include "simulateur.h"
#include "tache.h"
#include "tachecomposite.h"
#include "dependance.h"
#include "workflow.h"
#include "Types.h"
#include "serialiseurjson.h"
#include "serialiseurxml.h"

#include <QApplication>
#include <QEvent>
#include <QGraphicsItem>
#include <QMouseEvent>
#include <QGraphicsPathItem>
#include <QGraphicsPolygonItem>
#include <QPainterPath>
#include <QPolygonF>
#include <QVector>
#include <QBrush>
#include <QColor>
#include <QFileInfo>
#include <QFileDialog>
#include <QFont>
#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QHash>
#include <QMessageBox>
#include <QPen>
#include <QSignalBlocker>
#include <QTableWidgetItem>
#include <QTime>
#include <QUndoStack>
#include <QSettings>
#include <QDesktopServices>
#include <algorithm>
#include <cmath>
#include <type_traits>
#include <QAction>
#include <QMenu>
#include <QToolButton>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QSpinBox>
#include <set>


namespace {

constexpr double VITESSE_MIN = 1.0;
constexpr double VITESSE_MAX = 64.0; // Modifiable jusqu'à 3600.0 (limite de Simulateur::setVitesse)
constexpr double FACTEUR_VITESSE = 2.0;

constexpr int ROLE_ID_GRAPHIQUE = 0;

qint64 dureeEnSecondes(Duration d)
{
    return static_cast<qint64>(d.count());
}

QTime secondesVersQTime(qint64 totalSecondes)
{
    const qint64 borne = std::clamp<qint64>(totalSecondes, 0, 86399); // 23:59:59 max
    return QTime(0, 0, 0).addSecs(static_cast<int>(borne));
}

int indexComboDepuisEtat(Etat etat)
{
    // Ordre des items dans ui->comboBoxEtat (mainwindow.ui)
    switch (etat) {
    case Etat::EN_ATTENTE:
        return 0;
    case Etat::EN_COURS:
        return 1;
    case Etat::REUSSIE:
        return 2;
    case Etat::ECHOUEE:
        return 3;
    case Etat::ANNULEE:
        return 4;
    case Etat::IGNOREE:
        return 5;
    }
    return 0;
}

Duration qTimeVersDuree(const QTime& temps)
{
    const qint64 secondes = static_cast<qint64>(QTime(0, 0, 0).secsTo(temps));
    if constexpr (std::is_arithmetic_v<Duration>)
        return static_cast<Duration>(secondes);
    else
        return Duration(secondes);
}

Etat etatDepuisIndexCombo(int index)
{
    // Ordre des items définis dans ui->comboBoxEtat (mainwindow.ui)
    switch (index) {
    case 0:
        return Etat::EN_ATTENTE;
    case 1:
        return Etat::EN_COURS;
    case 2:
        return Etat::REUSSIE;
    case 3:
        return Etat::ECHOUEE;
    case 4:
        return Etat::ANNULEE;
    case 5:
        return Etat::IGNOREE;
    default:
        return Etat::EN_ATTENTE;
    }
}

QColor couleurDepuisEtat(Etat etat)
{
    switch (etat) {
    case Etat::EN_ATTENTE:
        return QColor(236, 240, 241); // Gris clair
    case Etat::EN_COURS:
        return QColor(214, 234, 248); // Bleu clair
    case Etat::REUSSIE:
        return QColor(212, 239, 223); // Vert clair
    case Etat::ECHOUEE:
        return QColor(250, 219, 216); // Rouge clair
    case Etat::ANNULEE:
        return QColor(252, 243, 207); // Jaune pâle
    case Etat::IGNOREE:
        return QColor(235, 222, 240); // Violet pâle
    }
    return Qt::white;
}

int compterElementsRecursif(const AbstractTache* element)
{
    if (!element)
        return 0;

    int total = 1;
    if (const auto* composite = dynamic_cast<const TacheComposite*>(element))
        for (const auto& enfant : composite->enfants())
            total += compterElementsRecursif(enfant.get());

    return total;
}

QColor couleurDepuisCondition(ConditionDependance condition)
{
    switch (condition) {
    case ConditionDependance::SUCCES:
        return QColor(39, 174, 96);  // Vert
    case ConditionDependance::ECHEC:
        return QColor(192, 57, 43);  // Rouge
    case ConditionDependance::TERMINEE:
        return QColor(41, 128, 185); // Bleu
    }
    return QColor(52, 73, 94);
}

void dessinerFlecheDependance(QGraphicsScene* scene, const QRectF& rectSource, const QRectF& rectDest, const Dependance& dep, int decalageRang)
{
    const QColor couleur = couleurDepuisCondition(dep.condition());
    const bool satisfaite = dep.estSatisfaite();

    // Trait plein si la dépendance est satisfaite, pointillé sinon
    QPen pen(couleur, satisfaite ? 2.2 : 1.5, satisfaite ? Qt::SolidLine : Qt::DotLine);

    // Sort par la droite de la source et entre par la droite de la destination
    const QPointF depart(rectSource.right(), rectSource.center().y());
    const QPointF arrivee(rectDest.right(), rectDest.center().y());
    const qreal decalageX = 32.0 + 18.0 * decalageRang;
    const qreal xControle = std::max(depart.x(), arrivee.x()) + decalageX;

    QPainterPath chemin(depart);
    chemin.cubicTo(QPointF(xControle, depart.y()), QPointF(xControle, arrivee.y()), arrivee);

    auto* itemChemin = scene->addPath(chemin, pen);
    itemChemin->setZValue(5.0);

    // Pointe de flèche entrant horizontalement vers la gauche sur rectDest.right()
    constexpr qreal tailleFleche = 8.0;
    QPolygonF pointe;
    pointe << arrivee
           << QPointF(arrivee.x() + tailleFleche, arrivee.y() - tailleFleche * 0.55)
           << QPointF(arrivee.x() + tailleFleche, arrivee.y() + tailleFleche * 0.55);

    auto* itemPointe = scene->addPolygon(pointe, QPen(couleur, 1.0), QBrush(couleur));
    itemPointe->setZValue(6.0);

    // Étiquette de condition au sommet de la courbe
    const QPointF pointMilieu = chemin.pointAtPercent(0.5);
    auto* etiquette = scene->addText(conditionVersChaine(dep.condition()));
    QFont police = etiquette->font();
    police.setPointSize(8);
    police.setBold(satisfaite);
    etiquette->setFont(police);
    etiquette->setDefaultTextColor(couleur);
    etiquette->setPos(pointMilieu.x() + 2.0, pointMilieu.y() - 10.0);
    etiquette->setZValue(7.0);
}

QModelIndex calculerIndexParentInsertion(const ModeleElements* modele, const QModelIndex& indexSelectionne)
{
    if (!modele || !indexSelectionne.isValid())
        return QModelIndex();

    AbstractTache* cible = modele->elementDepuisIndex(indexSelectionne);
    if (dynamic_cast<TacheComposite*>(cible) != nullptr)
        return indexSelectionne.siblingAtColumn(0);

    return indexSelectionne.parent();
}

std::unique_ptr<ISerialiseur> creerSerialiseurDepuisChemin(const QString& chemin)
{
    const QString ext = QFileInfo(chemin).suffix();
    if (ext.compare(QStringLiteral("json"), Qt::CaseInsensitive) == 0)
        return std::make_unique<SerialiseurJson>();
    return std::make_unique<SerialiseurXml>();
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_modele(new ModeleElements(this))
    , m_simulateur(new Simulateur(m_modele, this))
    , m_pileAnnulation(new QUndoStack(this))
{
    ui->setupUi(this);

    // Le marqueur [*] est affiché automatiquement par Qt quand setWindowModified(true) est appelé
    setWindowTitle(tr("Gestionnaire de tâches (Job Scheduler)[*]"));
    setWindowModified(false);

    // 1. Configuration des vues (proxy, QTreeView, QGraphicsScene, journal), validateurs et signaux/slots
    initialiserVues();
    initialiserValidateurs();
    initialiserConnexions();
    initialiserPanneauDependances();
    initialiserMenuFiltre();

    // 2. Restauration des préférences sauvegardées (écrase les tailles par défaut si existantes)
    chargerPreferences();

    // 3. État initial cohérent de l'interface (aucun élément sélectionné au démarrage)
    afficherProprietes(nullptr);
    rafraichirVisualisation();
    mettreAJourActions();
    mettreAJourBarreEtat();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onActionNouveauTriggered()
{
    if (!confirmerAbandonModifications())
        return;

    // Arrête la simulation si elle est active ou en pause (réactive aussi l'édition dans l'UI)
    if (m_simulateur && (m_simulateur->estActif() || m_simulateur->tempsSimule().isValid()))
        m_simulateur->arreter();

    m_elementSelectionne = nullptr;
    if (m_modele)
        m_modele->vider();
    if (m_pileAnnulation)
        m_pileAnnulation->clear();

    // Réinitialisé après vider() car ModeleElements::vider() peut émettre modeleModifie()
    m_cheminFichierCourant.clear();
    m_estModifie = false;
    setWindowTitle(tr("Gestionnaire de tâches (Job Scheduler)[*]"));
    setWindowModified(false);

    afficherProprietes(nullptr);
    rafraichirVisualisation();
    mettreAJourActions();
    mettreAJourBarreEtat();
}


void MainWindow::onActionOuvrirTriggered()
{
    if (!confirmerAbandonModifications())
        return;

    const QString extXml = SerialiseurXml().extensionParDefaut();   // "task"
    const QString extJson = SerialiseurJson().extensionParDefaut(); // "json"
    const QString filtre = tr("Tous les projets (*.%1 *.%2);;Projet XML (*.%1);;Fichier JSON (*.%2)").arg(extXml, extJson);

    const QString chemin = QFileDialog::getOpenFileName(this, tr("Ouvrir un projet"), QString(), filtre);
    if (chemin.isEmpty() || !m_modele)
        return;

    if (m_simulateur && (m_simulateur->estActif() || m_simulateur->tempsSimule().isValid()))
        m_simulateur->arreter();

    const std::unique_ptr<ISerialiseur> serialiseur = creerSerialiseurDepuisChemin(chemin);

    if (!m_modele->charger(chemin, *serialiseur))
    {
        QMessageBox::critical(this, tr("Erreur d'ouverture"),
            tr("Impossible de charger le fichier :\n%1\n\n"
               "Vérifiez que le fichier est valide et conforme au format attendu.").arg(chemin));
        return;
    }

    if (m_pileAnnulation)
        m_pileAnnulation->clear();

    // Réinitialisé après charger() car les ajouts dans le modèle émettent modeleModifie()
    m_elementSelectionne = nullptr;
    m_cheminFichierCourant = chemin;
    m_estModifie = false;

    setWindowTitle(tr("%1[*] — Gestionnaire de tâches (Job Scheduler)").arg(QFileInfo(chemin).fileName()));
    setWindowModified(false);

    ui->treeViewNavigation->expandAll();
    afficherProprietes(nullptr);
    rafraichirVisualisation();
    mettreAJourActions();
    mettreAJourBarreEtat();
    ui->statusbar->showMessage(tr("Projet chargé : %1").arg(chemin), 3000);
}


void MainWindow::onActionEnregistrerTriggered()
{
    if (!m_modele)
        return;

    const QString extXml = SerialiseurXml().extensionParDefaut();   // "task"
    const QString extJson = SerialiseurJson().extensionParDefaut(); // "json"

    QString chemin = m_cheminFichierCourant;
    if (chemin.isEmpty())
    {
        const QString filtreXml = tr("Projet XML (*.%1)").arg(extXml);
        const QString filtreJson = tr("Fichier JSON (*.%1)").arg(extJson);
        QString filtreSelectionne = filtreXml;

        chemin = QFileDialog::getSaveFileName(this, tr("Enregistrer le projet"), QString(), filtreXml + QStringLiteral(";;") + filtreJson, &filtreSelectionne);

        if (chemin.isEmpty())
            return;

        // Ajoute automatiquement l'extension correspondant au filtre choisi si omise
        if (QFileInfo(chemin).suffix().isEmpty())
        {
            const QString extChoisie = (filtreSelectionne == filtreJson) ? extJson : extXml;
            chemin += QLatin1Char('.') + extChoisie;
        }
    }

    const std::unique_ptr<ISerialiseur> serialiseur = creerSerialiseurDepuisChemin(chemin);

    if (!m_modele->enregistrer(chemin, *serialiseur))
    {
        QMessageBox::critical(this, tr("Erreur d'enregistrement"), tr("Impossible d'enregistrer le fichier :\n%1").arg(chemin));
        return;
    }

    m_cheminFichierCourant = chemin;
    m_estModifie = false;

    setWindowTitle(tr("%1[*] — Gestionnaire de tâches (Job Scheduler)").arg(QFileInfo(chemin).fileName()));
    setWindowModified(false);

    mettreAJourBarreEtat();
    ui->statusbar->showMessage(tr("Projet enregistré : %1").arg(chemin), 3000);
}


void MainWindow::onActionExporterJSONTriggered()
{
    if (!m_modele)
        return;

    const SerialiseurJson serialiseurJson;
    const QString extJson = serialiseurJson.extensionParDefaut(); // "json"

    QString chemin = QFileDialog::getSaveFileName(this, tr("Exporter au format JSON"), m_cheminFichierCourant.isEmpty() ? QString() : QFileInfo(m_cheminFichierCourant).completeBaseName() + QLatin1Char('.') + extJson, tr("Fichier JSON (*.%1)").arg(extJson));

    if (chemin.isEmpty())
        return;

    if (QFileInfo(chemin).suffix().isEmpty())
        chemin += QLatin1Char('.') + extJson;

    if (!m_modele->enregistrer(chemin, serialiseurJson))
    {
        QMessageBox::critical(this, tr("Erreur d'export"), tr("Impossible d'exporter le modèle vers :\n%1").arg(chemin));
        return;
    }

    ui->statusbar->showMessage(tr("Export JSON réussi : %1").arg(chemin), 3000);
}

void MainWindow::onActionExporterXMLTriggered()
{
    if (!m_modele)
        return;

    const SerialiseurXml serialiseurXml;
    const QString extXml = serialiseurXml.extensionParDefaut(); // "task"

    QString chemin = QFileDialog::getSaveFileName(this, tr("Exporter au format XML"), m_cheminFichierCourant.isEmpty() ? QString() : QFileInfo(m_cheminFichierCourant).completeBaseName() + QLatin1Char('.') + extXml, tr("Fichier XML (*.%1)").arg(extXml));

    if (chemin.isEmpty())
        return;

    if (QFileInfo(chemin).suffix().isEmpty())
        chemin += QLatin1Char('.') + extXml;

    if (!m_modele->enregistrer(chemin, serialiseurXml))
    {
        QMessageBox::critical(this, tr("Erreur d'export"), tr("Impossible d'exporter le modèle vers :\n%1").arg(chemin));
        return;
    }

    ui->statusbar->showMessage(tr("Export XML réussi : %1").arg(chemin), 3000);
}


void MainWindow::onActionQuitterTriggered()
{
    if (!confirmerAbandonModifications())
        return;

    if (m_simulateur && (m_simulateur->estActif() || m_simulateur->tempsSimule().isValid()))
        m_simulateur->arreter();

    sauvegarderPreferences();
    close();
}


void MainWindow::onActionAnnulerTriggered()
{
    if (m_pileAnnulation && m_pileAnnulation->canUndo())
    {
        m_pileAnnulation->undo();
        afficherProprietes(m_elementSelectionne);
        rafraichirVisualisation();
        mettreAJourActions();
    }
}


void MainWindow::onActionRetablirTriggered()
{
    if (m_pileAnnulation && m_pileAnnulation->canRedo())
    {
        m_pileAnnulation->redo();
        afficherProprietes(m_elementSelectionne);
        rafraichirVisualisation();
        mettreAJourActions();
    }
}


void MainWindow::onActionSupprimerTriggered()
{
    if (!m_elementSelectionne || !m_modele)
        return;

    const QString idASupprimer = m_elementSelectionne->id();
    const QString titre = m_elementSelectionne->titre();

    QString message = tr("Voulez-vous vraiment supprimer « %1 » ?").arg(titre);
    if (const auto* composite = dynamic_cast<const TacheComposite*>(m_elementSelectionne))
        if (composite->nombreEnfants() > 0)
            message += tr("\nTous les sous-éléments contenus (%1) seront également supprimés.").arg(composite->nombreEnfants());

    const auto reponse = QMessageBox::question(this, tr("Confirmer la suppression"), message, QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (reponse != QMessageBox::Yes)
        return;

    // Évite un pointeur pendant avant que le modèle ne détruise l'objet
    m_elementSelectionne = nullptr;

    if (!m_modele->supprimerTache(idASupprimer))
    {
        ui->statusbar->showMessage(tr("Échec de la suppression de « %1 ».").arg(titre), 3000);
        return;
    }

    // Resynchronise avec la nouvelle sélection éventuelle de l'arbre
    const QModelIndex nouvelIndexSource = indexSourceCourant();
    m_elementSelectionne = nouvelIndexSource.isValid() ? m_modele->elementDepuisIndex(nouvelIndexSource) : nullptr;

    afficherProprietes(m_elementSelectionne);
    rafraichirVisualisation();
    mettreAJourActions();
    mettreAJourBarreEtat();
    mettreAJourPanneauDependances();
}


void MainWindow::onActionRenommerTriggered()
{
    const QModelIndex indexVue = ui->treeViewNavigation->currentIndex();
    if (!indexVue.isValid())
        return;

    const QModelIndex indexTitre = indexVue.siblingAtColumn(ModeleElements::ColTitre);
    ui->treeViewNavigation->setCurrentIndex(indexTitre);
    ui->treeViewNavigation->setFocus();
    ui->treeViewNavigation->edit(indexTitre);
}


void MainWindow::onActionNouvelleTacheTriggered()
{
    if (!m_modele)
        return;

    const QModelIndex indexParent = calculerIndexParentInsertion(m_modele, indexSourceCourant());
    auto tache = std::make_unique<Tache>(genererTitreUnique(tr("Nouvelle tâche")));
    AbstractTache* pointeurBrut = tache.get();

    if (!m_modele->ajouterTache(std::move(tache), indexParent))
        return;

    const QModelIndex nouvelIndexSource = m_modele->indexDepuisElement(pointeurBrut);
    const QModelIndex nouvelIndexVue = m_proxyFiltre ? m_proxyFiltre->mapFromSource(nouvelIndexSource) : nouvelIndexSource;

    if (nouvelIndexVue.isValid())
    {
        if (nouvelIndexVue.parent().isValid())
            ui->treeViewNavigation->expand(nouvelIndexVue.parent());

        ui->treeViewNavigation->setCurrentIndex(nouvelIndexVue);
    }
    mettreAJourPanneauDependances();
}


void MainWindow::onActionNouvelleChaineTriggered()
{
    if (!m_modele)
        return;

    const QModelIndex indexParent = calculerIndexParentInsertion(m_modele, indexSourceCourant());
    auto chaine = std::make_unique<ChaineTaches>(genererTitreUnique(tr("Nouvelle chaîne")));
    AbstractTache* pointeurBrut = chaine.get();

    if (!m_modele->ajouterTache(std::move(chaine), indexParent))
        return;

    const QModelIndex nouvelIndexSource = m_modele->indexDepuisElement(pointeurBrut);
    const QModelIndex nouvelIndexVue = m_proxyFiltre ? m_proxyFiltre->mapFromSource(nouvelIndexSource) : nouvelIndexSource;

    if (nouvelIndexVue.isValid())
    {
        if (nouvelIndexVue.parent().isValid())
            ui->treeViewNavigation->expand(nouvelIndexVue.parent());

        ui->treeViewNavigation->setCurrentIndex(nouvelIndexVue);
    }

    mettreAJourPanneauDependances();
}


void MainWindow::onActionNouveauWorkflowTriggered()
{
    if (!m_modele) {
        return;
    }

    const QModelIndex indexParent = calculerIndexParentInsertion(m_modele, indexSourceCourant());
    auto workflow = std::make_unique<Workflow>(genererTitreUnique(tr("Nouveau workflow")));
    AbstractTache* pointeurBrut = workflow.get();

    if (!m_modele->ajouterTache(std::move(workflow), indexParent))
        return;

    const QModelIndex nouvelIndexSource = m_modele->indexDepuisElement(pointeurBrut);
    const QModelIndex nouvelIndexVue =
        m_proxyFiltre ? m_proxyFiltre->mapFromSource(nouvelIndexSource) : nouvelIndexSource;

    if (nouvelIndexVue.isValid())
    {
        if (nouvelIndexVue.parent().isValid())
            ui->treeViewNavigation->expand(nouvelIndexVue.parent());

        ui->treeViewNavigation->setCurrentIndex(nouvelIndexVue);
    }

    mettreAJourPanneauDependances();
}

void MainWindow::onAjouterDependance() {
    Workflow* wf = workflowCourant();
    if (!wf)
        return;

    const QString idSource = ui->comboBoxDepSource->currentData().toString();
    const QString idDestination = ui->comboBoxDepDestination->currentData().toString();
    const auto condition = ui->comboBoxDepCondition->currentData().value<ConditionDependance>();

    if (idSource == idDestination) {
        QMessageBox::warning(this, tr("Dépendance invalide"), tr("Un élément ne peut pas dépendre de lui-même."));
        return;
    }

    AbstractTache* source = m_modele->trouverParId(idSource);
    AbstractTache* destination = m_modele->trouverParId(idDestination);
    if (!source || !destination)
        return;

    Dependance nouvelleDep(source, destination, condition);
    if (!wf->ajouterDependance(nouvelleDep)) {
        QMessageBox::warning(this, tr("Dépendance refusée"), tr("Impossible d'ajouter cette dépendance : elle existe déjà ou créerait un cycle bloquant."));
        return;
    }

    mettreAJourPanneauDependances();
    onModeleModifie();
}

void MainWindow::onSupprimerDependance() {
    Workflow* wf = workflowCourant();
    const int ligne = ui->tableWidgetDependances->currentRow();
    if (!wf || ligne < 0)
        return;

    const QString idSource = ui->tableWidgetDependances->item(ligne, 0)->data(Qt::UserRole).toString();
    const QString idDestination = ui->tableWidgetDependances->item(ligne, 2)->data(Qt::UserRole).toString();

    const AbstractTache* source = m_modele->trouverParId(idSource);
    const AbstractTache* destination = m_modele->trouverParId(idDestination);

    if (wf->supprimerDependance(source, destination))
    {
        mettreAJourPanneauDependances();
        onModeleModifie();
    }
}


bool MainWindow::demanderRessourcesSimulation(int& nbMachines, int& coeursParMachine)
{
    QDialog dialogue(this);
    dialogue.setWindowTitle(tr("Ressources disponibles pour la simulation"));
    dialogue.setModal(true);

    auto* layout = new QFormLayout(&dialogue);

    auto* spinMachines = new QSpinBox(&dialogue);
    spinMachines->setRange(1, 1024);
    spinMachines->setValue(std::max(1, nbMachines));

    auto* spinCoeurs = new QSpinBox(&dialogue);
    spinCoeurs->setRange(1, 4096);
    spinCoeurs->setValue(std::max(1, coeursParMachine));

    auto* lblResume = new QLabel(&dialogue);
    auto mettreAJourResume = [lblResume, spinMachines, spinCoeurs]() {
        const int m = spinMachines->value();
        const int c = spinCoeurs->value();
        lblResume->setText(tr("Capacité totale : %1 cœur(s) (%2 machine(s) × %3 cœur(s))").arg(m * c).arg(m).arg(c));
    };
    mettreAJourResume();

    connect(spinMachines, &QSpinBox::valueChanged, &dialogue, mettreAJourResume);
    connect(spinCoeurs, &QSpinBox::valueChanged, &dialogue, mettreAJourResume);

    layout->addRow(tr("Nombre de machines :"), spinMachines);
    layout->addRow(tr("Cœurs par machine :"), spinCoeurs);
    layout->addRow(lblResume);

    auto* boutons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialogue);
    connect(boutons, &QDialogButtonBox::accepted, &dialogue, &QDialog::accept);
    connect(boutons, &QDialogButtonBox::rejected, &dialogue, &QDialog::reject);
    layout->addRow(boutons);

    if (dialogue.exec() != QDialog::Accepted)
        return false;

    nbMachines = spinMachines->value();
    coeursParMachine = spinCoeurs->value();
    return true;
}

void MainWindow::onActionDemarrerTriggered()
{
    if (!m_simulateur || !m_modele)
        return;

    if (m_modele->racines().empty())
    {
        ui->statusbar->showMessage(tr("Aucun élément à simuler."), 3000);
        return;
    }

    if (m_modele->contientCycle())
    {
        onCycleDetecte(tr("Impossible de démarrer la simulation : le modèle contient un cycle de dépendances."));
        return;
    }

    int nbMachines = m_simulateur->nombreMachines();
    int coeursParMachine = m_simulateur->coeursParMachine();
    if (!demanderRessourcesSimulation(nbMachines, coeursParMachine))
        return; // Annulation par l'utilisateur

    m_simulateur->configurerRessources(nbMachines, coeursParMachine);
    m_simulateur->demarrer();
    mettreAJourActions();
    mettreAJourBarreEtat();
}

void MainWindow::onRessourcesInsuffisantes(const QString& message)
{
    onSimulationMiseAJour();
    ui->statusbar->showMessage(tr("Simulation arrêtée : ressources insuffisantes."), 5000);
    QMessageBox::critical(this, tr("Ressources insuffisantes"), message);
}


void MainWindow::onActionSuspendreTriggered()
{
    if (!m_simulateur || !m_simulateur->estActif())
        return;

    m_simulateur->mettreEnPause();
    mettreAJourActions();
    mettreAJourBarreEtat();
}


void MainWindow::onActionReprendreTriggered()
{
    if (!m_simulateur || m_simulateur->estActif())
        return;

    if (m_modele && m_modele->contientCycle())
    {
        onCycleDetecte(tr("Impossible de reprendre : le modèle contient un cycle de dépendances."));
        return;
    }

    // Simulateur::demarrer() relance le timer sur le temps simulé courant
    m_simulateur->demarrer();
    mettreAJourActions();
    mettreAJourBarreEtat();
}


void MainWindow::onActionArreterTriggered()
{
    if (!m_simulateur)
        return;

    m_simulateur->arreter();
    onSimulationMiseAJour();
}


void MainWindow::onActionDocumentationTriggered()
{
    // Tente d'ouvrir la documentation Doxygen générée à côté de l'exécutable
    const QString cheminDoc = QCoreApplication::applicationDirPath() + QStringLiteral("/doc/html/index.html");
    if (QFileInfo::exists(cheminDoc))
    {
        QDesktopServices::openUrl(QUrl::fromLocalFile(cheminDoc));
        return;
    }

    QMessageBox::information(this, tr("Documentation — Gestionnaire de tâches"),
        tr("<h3>Utilisation rapide</h3>"
           "<ul>"
           "<li><b>Ctrl+T</b> : ajouter une tâche dans le conteneur sélectionné (ou à la racine).</li>"
           "<li><b>Double-clic / F2</b> : renommer directement un élément dans l'arbre.</li>"
           "<li><b>Suppr</b> : supprimer l'élément sélectionné et son contenu.</li>"
           "<li><b>F5 / F6 / F7 / F8</b> : démarrer, suspendre, reprendre ou arrêter la simulation.</li>"
           "<li><b>Ctrl+N / Ctrl+O / Ctrl+S</b> : nouveau projet, ouvrir ou enregistrer.</li>"
           "</ul>"));
}


void MainWindow::onActionAProposTriggered()
{
    QMessageBox::about(
        this,
        tr("À propos — Gestionnaire de tâches"),
        tr("<h3>Gestionnaire de tâches (Job Scheduler)</h3>"
           "<p>Application de gestion et de simulation de tâches, chaînes et workflows, "
           "réalisée dans le cadre du Meta-Projet LAOA à l'ensIIE.</p>"
           "<p><b>Auteurs :</b> ASSOGBA Jean-Marie &amp; BARRO Lamine</p>"
           "<p><b>Framework :</b> Qt %1</p>")
            .arg(QStringLiteral(QT_VERSION_STR)));
}


void MainWindow::onActionAfficherNavigationTriggered(bool /*checked*/)
{

}


void MainWindow::onActionAfficherVisualisationTriggered(bool /*checked*/)
{

}


void MainWindow::onActionAfficherProprietesTriggered(bool /*checked*/)
{

}


void MainWindow::onActionAfficherBarreOutilsTriggered(bool /*checked*/)
{

}

void MainWindow::onSelectionChangee(const QModelIndex& courant, const QModelIndex& precedent)
{
    Q_UNUSED(precedent);

    QModelIndex indexSource;
    if (courant.isValid())
        indexSource = m_proxyFiltre ? m_proxyFiltre->mapToSource(courant) : courant;

    m_elementSelectionne = (m_modele && indexSource.isValid()) ? m_modele->elementDepuisIndex(indexSource) : nullptr;

    afficherProprietes(m_elementSelectionne);
    rafraichirVisualisation();
    mettreAJourActions();
    mettreAJourPanneauDependances();
}

void MainWindow::onRechercheModifiee(const QString& texte)
{
    if (!m_proxyFiltre)
        return;

    const QString motif = texte.trimmed();
    // setFilterFixedString évite les erreurs si l'utilisateur tape des caractères spéciaux ([, *, (, etc.)
    m_proxyFiltre->setFilterFixedString(motif);

    if (!motif.isEmpty())
    {
        // Déplie l'arbre pour rendre immédiatement visibles les sous-éléments correspondants
        ui->treeViewNavigation->expandAll();
    }

    // Si l'élément précédemment sélectionné a été masqué par le filtre, synchronise le panneau Propriétés
    if (!ui->treeViewNavigation->currentIndex().isValid() && m_elementSelectionne != nullptr)
    {
        m_elementSelectionne = nullptr;
        afficherProprietes(nullptr);
        rafraichirVisualisation();
        mettreAJourActions();
    }
}

void MainWindow::onZoomIn()
{
    constexpr double pasZoom = 1.2;
    constexpr double zoomMax = 4.0;

    m_facteurZoom = std::clamp(m_facteurZoom * pasZoom, 0.25, zoomMax);

    ui->graphicsViewVisualisation->resetTransform();
    ui->graphicsViewVisualisation->scale(m_facteurZoom, m_facteurZoom);

    ui->btnZoomIn->setEnabled(m_facteurZoom < zoomMax);
    ui->btnZoomOut->setEnabled(true);
    ui->btnZoomReset->setText(QStringLiteral("%1%").arg(static_cast<int>(std::lround(m_facteurZoom * 100.0))));

    mettreAJourBarreEtat();
}

void MainWindow::onZoomOut()
{
    constexpr double pasZoom = 1.2;
    constexpr double zoomMin = 0.25;

    m_facteurZoom = std::clamp(m_facteurZoom / pasZoom, zoomMin, 4.0);

    ui->graphicsViewVisualisation->resetTransform();
    ui->graphicsViewVisualisation->scale(m_facteurZoom, m_facteurZoom);

    ui->btnZoomOut->setEnabled(m_facteurZoom > zoomMin);
    ui->btnZoomIn->setEnabled(true);
    ui->btnZoomReset->setText(QStringLiteral("%1%").arg(static_cast<int>(std::lround(m_facteurZoom * 100.0))));

    mettreAJourBarreEtat();
}

void MainWindow::onZoomReset()
{
    m_facteurZoom = 1.0;

    ui->graphicsViewVisualisation->resetTransform();

    ui->btnZoomIn->setEnabled(true);
    ui->btnZoomOut->setEnabled(true);
    ui->btnZoomReset->setText(QStringLiteral("100%"));

    mettreAJourBarreEtat();
}

void MainWindow::onProprietesGeneralesModifiees()
{
    if (m_blocageSignauxProprietes || !m_elementSelectionne)
        return;

    bool modifie = false;

    // 1. Titre (avec contrôle du validateur, d'unicité et du setter métier)
    if (ui->lineEditTitre->hasAcceptableInput())
    {
        const QString nouveauTitre = ui->lineEditTitre->text().trimmed();
        if (nouveauTitre != m_elementSelectionne->titre())
        {
            if (m_modele && m_modele->titreExisteDeja(nouveauTitre, m_elementSelectionne))
            {
                const QSignalBlocker b(ui->lineEditTitre);
                ui->lineEditTitre->setText(m_elementSelectionne->titre());
                const QString msg = tr("Le titre « %1 » est déjà utilisé par un autre élément.").arg(nouveauTitre);
                ui->statusbar->showMessage(msg, 4000);
                QMessageBox::warning(this, tr("Renommage refusé"), msg);
            }
            else if (m_elementSelectionne->setTitre(nouveauTitre))
                modifie = true;
            else
            {
                const QSignalBlocker b(ui->lineEditTitre);
                ui->lineEditTitre->setText(m_elementSelectionne->titre());
            }
        }
    }

    // 2. Description
    const QString nouvelleDesc = ui->plainTextDescription->toPlainText();
    if (nouvelleDesc != m_elementSelectionne->description())
    {
        m_elementSelectionne->setDescription(nouvelleDesc);
        modifie = true;
    }

    // 3. État
    const Etat nouvelEtat = etatDepuisIndexCombo(ui->comboBoxEtat->currentIndex());
    if (nouvelEtat != m_elementSelectionne->getEtat())
    {
        m_elementSelectionne->setEtat(nouvelEtat);
        modifie = true;
    }

    // 4. Échéance
    const QDateTime nouvelleEcheance = ui->dateTimeEcheance->dateTime();
    if (nouvelleEcheance != m_elementSelectionne->echeance())
    {
        m_elementSelectionne->setEcheance(nouvelleEcheance);
        modifie = true;
    }

    // 5. Champs spécifiques à une Tache (feuille)
    if (auto* tache = dynamic_cast<Tache*>(m_elementSelectionne))
    {
        const QString nouvelleCommande = ui->lineEditCommande->text().trimmed();
        if ((nouvelleCommande.isEmpty() || ui->lineEditCommande->hasAcceptableInput()) && nouvelleCommande != tache->commande())
        {
            tache->setCommande(nouvelleCommande);
            modifie = true;
        }

        const Duration nouvelleDuree = qTimeVersDuree(ui->timeEditDureePrevue->time());
        if (dureeEnSecondes(nouvelleDuree) != dureeEnSecondes(tache->dureePrevue()))
        {
            if (tache->setDureePrevue(nouvelleDuree))
                modifie = true;
            else
            {
                const QSignalBlocker b(ui->timeEditDureePrevue);
                ui->timeEditDureePrevue->setTime(
                    secondesVersQTime(dureeEnSecondes(tache->dureePrevue())));
                ui->statusbar->showMessage(
                    tr("La durée prévue doit être strictement supérieure à 0."), 3000);
            }
        }
    }

    if (modifie)
    {
        ui->progressBarProgression->setValue(std::clamp(static_cast<int>(std::lround(m_elementSelectionne->getProgression())), 0, 100));

        m_estModifie = true;
        setWindowModified(true);

        if (m_modele)
            m_modele->notifierModification(m_elementSelectionne);

        rafraichirVisualisation();
    }
}

void MainWindow::onPlanificationModifiee()
{
    if (m_blocageSignauxProprietes || !m_elementSelectionne)
        return;

    Planification& planif = m_elementSelectionne->planification();
    bool modifie = false;

    // 1. Type de planification (0 : Ponctuelle, 1 : Récurrente)
    const TypePlanification nouveauType = (ui->comboBoxTypePlanification->currentIndex() == 1) ? TypePlanification::RECURRENTE : TypePlanification::PONCTUELLE;
    const bool estRecurrente = (nouveauType == TypePlanification::RECURRENTE);

    ui->timeEditFrequence->setEnabled(estRecurrente);

    if (planif.gettype() != nouveauType)
    {
        planif.setType(nouveauType);
        modifie = true;
    }

    // 2. Date de début
    const QDateTime nouvelleDateDebut = ui->dateTimeDebut->dateTime();
    if (planif.getdateDebut() != nouvelleDateDebut)
    {
        planif.setDateDebut(nouvelleDateDebut);
        modifie = true;
    }

    // 3. Fréquence (uniquement pertinente en mode Récurrente)
    if (estRecurrente)
    {
        const Duration nouvelleFreq = qTimeVersDuree(ui->timeEditFrequence->time());
        if (dureeEnSecondes(nouvelleFreq) != dureeEnSecondes(planif.getfrequence())) {
            if (planif.setFrequence(nouvelleFreq))
                modifie = true;
            else
            {
                const QSignalBlocker b(ui->timeEditFrequence);
                ui->timeEditFrequence->setTime(
                    secondesVersQTime(dureeEnSecondes(planif.getfrequence())));
                ui->statusbar->showMessage(
                    tr("La fréquence de récurrence est invalide."), 3000);
            }
        }
    }

    // 4. Recalcul de la prochaine exécution affichée en lecture seule
    const QDateTime dateRef = (m_simulateur && m_simulateur->tempsSimule().isValid()) ? m_simulateur->tempsSimule() : QDateTime::currentDateTime();
    const QDateTime prochaine = planif.prochaineExecution(dateRef);

    {
        const QSignalBlocker b(ui->dateTimeProchaineExecution);
        ui->dateTimeProchaineExecution->setEnabled(prochaine.isValid());
        if (prochaine.isValid())
            ui->dateTimeProchaineExecution->setDateTime(prochaine);
    }

    if (modifie)
    {
        m_estModifie = true;
        setWindowModified(true);

        if (m_modele)
            m_modele->notifierModification(m_elementSelectionne);
    }
}

void MainWindow::onRessourcesModifiees()
{
    if (m_blocageSignauxProprietes || !m_elementSelectionne)
        return;

    auto* tache = dynamic_cast<Tache*>(m_elementSelectionne);
    if (!tache)
        return;

    Ressources& res = tache->ressources();
    bool modifie = false;

    // 1. Nombre de machines
    const int nbMachines = ui->spinBoxNombreMachines->value();
    if (nbMachines != res.getNombreMachines())
    {
        if (res.setNombreMachines(nbMachines))
            modifie = true;
        else
        {
            const QSignalBlocker b(ui->spinBoxNombreMachines);
            ui->spinBoxNombreMachines->setValue(res.getNombreMachines());
        }
    }

    // 2. Nombre de cœurs
    const int nbCoeurs = ui->spinBoxNombreCoeurs->value();
    if (nbCoeurs != res.getNombreCoeurs())
    {
        if (res.setNombreCoeurs(nbCoeurs))
            modifie = true;
        else
        {
            const QSignalBlocker b(ui->spinBoxNombreCoeurs);
            ui->spinBoxNombreCoeurs->setValue(res.getNombreCoeurs());
        }
    }

    // 3. Temps maximal
    const Duration nouveauTempsMax = qTimeVersDuree(ui->timeEditTempsMaximal->time());
    if (dureeEnSecondes(nouveauTempsMax) != dureeEnSecondes(res.getTempsMaximal())) {
        if (res.setTempsMaximal(nouveauTempsMax))
            modifie = true;
        else
        {
            const QSignalBlocker b(ui->timeEditTempsMaximal);
            ui->timeEditTempsMaximal->setTime(
                secondesVersQTime(dureeEnSecondes(res.getTempsMaximal())));
            ui->statusbar->showMessage(
                tr("Le temps maximal doit être strictement supérieur à 0."), 3000);
        }
    }

    if (modifie)
    {
        m_estModifie = true;
        setWindowModified(true);

        if (m_modele)
            m_modele->notifierModification(m_elementSelectionne);
    }
}

void MainWindow::onEffacerJournal()
{
    if (!m_elementSelectionne)
        return;

    auto* tache = dynamic_cast<Tache*>(m_elementSelectionne);
    if (!tache || tache->journal().estVide())
        return;

    tache->journal().vider();
    rafraichirJournal(tache);

    m_estModifie = true;
    setWindowModified(true);

    if (m_modele)
        m_modele->notifierModification(tache);
}

void MainWindow::onModeleModifie()
{
    m_estModifie = true;
    setWindowModified(true);

    // Vérifie que m_elementSelectionne existe encore dans le modèle (ex. après suppression ou vidage)
    if (m_elementSelectionne && (!m_modele || !m_modele->indexDepuisElement(m_elementSelectionne).isValid()))
    {
        m_elementSelectionne = nullptr;
        afficherProprietes(nullptr);
    }

    rafraichirVisualisation();
    mettreAJourActions();
    mettreAJourBarreEtat();
    mettreAJourPanneauDependances();
}

void MainWindow::onCycleDetecte(const QString& message)
{
    const QString texte = message.isEmpty() ? tr("Un cycle de dépendances a été détecté dans le workflow.") : message;

    ui->statusbar->showMessage(tr("Cycle détecté : %1").arg(texte), 5000);
    QMessageBox::warning(this, tr("Cycle de dépendances détecté"), texte);
}

void MainWindow::onSimulationMiseAJour()
{
    // Rafraîchissement global de l'interface (utile comme point d'entrée unique
    // si vous souhaitez déclencher une mise à jour complète depuis la simulation)
    if (m_elementSelectionne)
        afficherProprietes(m_elementSelectionne);

    rafraichirVisualisation();
    mettreAJourActions();
    mettreAJourBarreEtat();
}

void MainWindow::onTempsSimuleModifie(const QDateTime& nouveauTemps)
{
    // Met à jour la prochaine exécution affichée si un élément est sélectionné
    if (m_elementSelectionne && nouveauTemps.isValid())
    {
        const QDateTime prochaine = m_elementSelectionne->planification().prochaineExecution(nouveauTemps);
        const QSignalBlocker b(ui->dateTimeProchaineExecution);
        ui->dateTimeProchaineExecution->setEnabled(prochaine.isValid());
        if (prochaine.isValid())
            ui->dateTimeProchaineExecution->setDateTime(prochaine);
    }

    // mettreAJourBarreEtat() affiche déjà l'horloge simulée ; on évite ainsi d'écraser les autres infos
    mettreAJourBarreEtat();
}

void MainWindow::onEtatSimulateurModifie(bool actif)
{
    // Verrouille l'édition dans l'arbre pendant que la simulation tourne
    ui->treeViewNavigation->setEditTriggers(actif ? QAbstractItemView::NoEditTriggers : (QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed));

    // Verrouille les onglets d'édition mais laisse l'onglet Journal consultable en direct
    const bool editionAutorisee = (!actif && m_elementSelectionne != nullptr);
    const bool estTache = (dynamic_cast<const Tache*>(m_elementSelectionne) != nullptr);

    ui->tabGeneral->setEnabled(editionAutorisee);
    ui->tabPlanification->setEnabled(editionAutorisee);
    ui->tabRessources->setEnabled(editionAutorisee && estTache);
    ui->tabJournal->setEnabled(m_elementSelectionne != nullptr && estTache);
    ui->btnEffacerJournal->setEnabled(
        editionAutorisee && estTache && ui->tableWidgetJournal->rowCount() > 0);

    mettreAJourActions();
    mettreAJourBarreEtat();
}

void MainWindow::onElementMisAJour(AbstractTache* element)
{
    if (!element)
        return;

    // Rafraîchit l'élément dans QTreeView (ainsi que sa hiérarchie parente si besoin)
    if (m_modele)
    {
        m_modele->notifierModification(element);
        for (TacheComposite* ancetre = element->parent(); ancetre != nullptr; ancetre = ancetre->parent())
            m_modele->notifierModification(ancetre);
    }

    // Synchronise le panneau Propriétés si l'élément mis à jour est sélectionné
    // ou s'il appartient au conteneur (chaîne/workflow) actuellement sélectionné
    bool impacteSelection = (element == m_elementSelectionne);
    if (!impacteSelection && m_elementSelectionne)
    {
        for (const TacheComposite* ancetre = element->parent(); ancetre != nullptr; ancetre = ancetre->parent()) {
            if (ancetre == m_elementSelectionne)
            {
                impacteSelection = true;
                break;
            }
        }
    }

    if (impacteSelection)
        afficherProprietes(m_elementSelectionne);

    rafraichirVisualisation();
}

void MainWindow::onJournalMisAJour(const QString& idTache, const EntreeJournal& entree)
{
    // N'ajoute l'entrée à l'écran que si la tâche concernée est celle actuellement sélectionnée
    if (!m_elementSelectionne || m_elementSelectionne->id() != idTache)
        return;

    const int ligne = ui->tableWidgetJournal->rowCount();
    ui->tableWidgetJournal->insertRow(ligne);

    auto* itemHeure = new QTableWidgetItem(entree.heure.toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")));
    auto* itemMessage = new QTableWidgetItem(entree.message);

    ui->tableWidgetJournal->setItem(ligne, 0, itemHeure);
    ui->tableWidgetJournal->setItem(ligne, 1, itemMessage);
    ui->tableWidgetJournal->scrollToBottom();

    const bool simActive = (m_simulateur && m_simulateur->estActif());
    ui->btnEffacerJournal->setEnabled(!simActive);
}

void MainWindow::initialiserVues()
{
    // 1. Proxy de filtrage et de tri pour l'arbre de navigation
    m_proxyFiltre = new FiltreTachesProxyModel(this);
    m_proxyFiltre->setSourceModel(m_modele);
    m_proxyFiltre->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxyFiltre->setRecursiveFilteringEnabled(true); // Indispensable pour un arbre
    m_proxyFiltre->setFilterKeyColumn(-1);             // Recherche sur toutes les colonnes (titre, type, état...)

    ui->treeViewNavigation->setModel(m_proxyFiltre);
    ui->treeViewNavigation->setSortingEnabled(true);
    ui->treeViewNavigation->setContextMenuPolicy(Qt::CustomContextMenu);
    ui->treeViewNavigation->setUniformRowHeights(true);

    QHeaderView* headerArbre = ui->treeViewNavigation->header();
    headerArbre->setStretchLastSection(false);
    headerArbre->setSectionResizeMode(ModeleElements::ColTitre, QHeaderView::Stretch);
    headerArbre->setSectionResizeMode(ModeleElements::ColType, QHeaderView::ResizeToContents);
    headerArbre->setSectionResizeMode(ModeleElements::ColEtat, QHeaderView::ResizeToContents);
    headerArbre->setSectionResizeMode(ModeleElements::ColProgression, QHeaderView::ResizeToContents);
    headerArbre->setSectionResizeMode(ModeleElements::ColEcheance, QHeaderView::ResizeToContents);

    // Point d'attache pour un éventuel délégué (ex. barre de progression / édition directe) :
    // ui->treeViewNavigation->setItemDelegateForColumn(
    //     ModeleElements::ColProgression, new DelegueProgression(this));

    // 2. Scène et vue graphique (visualisation des chaînes / workflows)
    m_sceneVisualisation = new QGraphicsScene(this);
    ui->graphicsViewVisualisation->setScene(m_sceneVisualisation);
    ui->graphicsViewVisualisation->setRenderHint(QPainter::Antialiasing, true);
    ui->graphicsViewVisualisation->setRenderHint(QPainter::TextAntialiasing, true);
    ui->graphicsViewVisualisation->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    ui->graphicsViewVisualisation->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);

    // 3. Tableau du journal (onglet 4)
    QHeaderView* headerJournal = ui->tableWidgetJournal->horizontalHeader();
    headerJournal->setSectionResizeMode(0, QHeaderView::ResizeToContents); // Colonne "Heure"
    headerJournal->setSectionResizeMode(1, QHeaderView::Stretch);          // Colonne "Message"
    ui->tableWidgetJournal->verticalHeader()->setVisible(false);

    // 4. Proportions initiales du splitter (avant restauration éventuelle par QSettings)
    ui->splitterCentral->setSizes({260, 560, 380});

    // Détection des clics dans le vide (arbre) et des clics / désélections dans la vue graphique
    ui->treeViewNavigation->viewport()->installEventFilter(this);
    ui->graphicsViewVisualisation->viewport()->installEventFilter(this);
}

void MainWindow::initialiserValidateurs()
{
    // Titre : non vide, ne commence pas par un espace, 100 caractères maximum
    const QRegularExpression regexTitre(QStringLiteral(R"(^\S.{0,99}$)"));
    auto* validateurTitre = new QRegularExpressionValidator(regexTitre, ui->lineEditTitre);
    ui->lineEditTitre->setValidator(validateurTitre);
    ui->lineEditTitre->setMaxLength(100);

    // Commande : ne commence pas par un espace, pas de saut de ligne, 256 caractères maximum
    const QRegularExpression regexCommande(QStringLiteral(R"(^\S[^\r\n]{0,255}$)"));
    auto* validateurCommande = new QRegularExpressionValidator(regexCommande, ui->lineEditCommande);
    ui->lineEditCommande->setValidator(validateurCommande);
    ui->lineEditCommande->setMaxLength(256);

    // Barre de recherche : limite de longueur simple pour éviter les filtres abusifs
    ui->lineEditRecherche->setMaxLength(100);
}

void MainWindow::initialiserConnexions()
{

    // Menu
    connect(ui->actionAfficherBarreOutils, &QAction::triggered, this, &MainWindow::onActionAfficherBarreOutilsTriggered);
    connect(ui->actionAfficherProprietes, &QAction::triggered, this, &MainWindow::onActionAfficherProprietesTriggered);
    connect(ui->actionAfficherVisualisation, &QAction::triggered, this, &MainWindow::onActionAfficherVisualisationTriggered);
    connect(ui->actionAfficherNavigation, &QAction::triggered, this, &MainWindow::onActionAfficherNavigationTriggered);
    connect(ui->actionAPropos, &QAction::triggered, this, &MainWindow::onActionAProposTriggered);
    connect(ui->actionDocumentation, &QAction::triggered, this, &MainWindow::onActionDocumentationTriggered);
    connect(ui->actionArreter, &QAction::triggered, this, &MainWindow::onActionArreterTriggered);
    connect(ui->actionReprendre, &QAction::triggered, this, &MainWindow::onActionReprendreTriggered);
    connect(ui->actionSuspendre, &QAction::triggered, this, &MainWindow::onActionSuspendreTriggered);
    connect(ui->actionDemarrer, &QAction::triggered, this, &MainWindow::onActionDemarrerTriggered);
    connect(ui->actionNouveauWorkflow, &QAction::triggered, this, &MainWindow::onActionNouveauWorkflowTriggered);
    connect(ui->actionNouvelleChaine, &QAction::triggered, this, &MainWindow::onActionNouvelleChaineTriggered);
    connect(ui->actionNouvelleTache, &QAction::triggered, this, &MainWindow::onActionNouvelleTacheTriggered);
    connect(ui->actionRenommer, &QAction::triggered, this, &MainWindow::onActionRenommerTriggered);
    connect(ui->actionSupprimer, &QAction::triggered, this, &MainWindow::onActionSupprimerTriggered);
    connect(ui->actionRetablir, &QAction::triggered, this, &MainWindow::onActionRetablirTriggered);
    connect(ui->actionAnnuler, &QAction::triggered, this, &MainWindow::onActionAnnulerTriggered);
    connect(ui->actionQuitter, &QAction::triggered, this, &MainWindow::onActionQuitterTriggered);
    connect(ui->actionExporterJSON, &QAction::triggered, this, &MainWindow::onActionExporterJSONTriggered);
    connect(ui->actionEnregistrer, &QAction::triggered, this, &MainWindow::onActionEnregistrerTriggered);
    connect(ui->actionOuvrir, &QAction::triggered, this, &MainWindow::onActionOuvrirTriggered);
    connect(ui->actionNouveau, &QAction::triggered, this, &MainWindow::onActionNouveauTriggered);

    connect(m_pileAnnulation, &QUndoStack::canUndoChanged, ui->actionAnnuler, &QAction::setEnabled);
    connect(m_pileAnnulation, &QUndoStack::canRedoChanged, ui->actionRetablir, &QAction::setEnabled);

    // Panneau Navigation (recherche et sélection)
    connect(ui->lineEditRecherche, &QLineEdit::textChanged, this, &MainWindow::onRechercheModifiee);

    if (QItemSelectionModel* selection = ui->treeViewNavigation->selectionModel())
        connect(selection, &QItemSelectionModel::currentChanged, this, &MainWindow::onSelectionChangee);

    connect(m_modele, &ModeleElements::titreRefuse, this, [this](const QString& message) {
        ui->statusbar->showMessage(message, 4000);
        QMessageBox::warning(this, tr("Renommage refusé"), message);
    });

    // Optionnel : menu contextuel sur l'arbre
    // connect(ui->treeViewNavigation, &QTreeView::customContextMenuRequested, this, &MainWindow::onMenuContextuelArbre);

    // Panneau Visualisation (contrôles de zoom)
    connect(ui->btnZoomIn, &QToolButton::clicked, this, &MainWindow::onZoomIn);
    connect(ui->btnZoomOut, &QToolButton::clicked, this, &MainWindow::onZoomOut);
    connect(ui->btnZoomReset, &QToolButton::clicked, this, &MainWindow::onZoomReset);

    // Panneau Propriétés — Onglet 1 : Général
    connect(ui->lineEditTitre, &QLineEdit::editingFinished, this, &MainWindow::onProprietesGeneralesModifiees);
    connect(ui->plainTextDescription, &QPlainTextEdit::textChanged, this, &MainWindow::onProprietesGeneralesModifiees);
    connect(ui->comboBoxEtat, &QComboBox::currentIndexChanged, this, &MainWindow::onProprietesGeneralesModifiees);
    connect(ui->dateTimeEcheance, &QDateTimeEdit::dateTimeChanged, this, &MainWindow::onProprietesGeneralesModifiees);
    connect(ui->lineEditCommande, &QLineEdit::editingFinished, this, &MainWindow::onProprietesGeneralesModifiees);
    connect(ui->timeEditDureePrevue, &QTimeEdit::timeChanged, this, &MainWindow::onProprietesGeneralesModifiees);

    // Panneau Propriétés — Onglet 2 : Planification
    connect(ui->comboBoxTypePlanification, &QComboBox::currentIndexChanged, this, &MainWindow::onPlanificationModifiee);
    connect(ui->dateTimeDebut, &QDateTimeEdit::dateTimeChanged, this, &MainWindow::onPlanificationModifiee);
    connect(ui->timeEditFrequence, &QTimeEdit::timeChanged, this, &MainWindow::onPlanificationModifiee);

    // Panneau Propriétés — Onglet 3 : Ressources
    connect(ui->spinBoxNombreMachines, &QSpinBox::valueChanged, this, &MainWindow::onRessourcesModifiees);
    connect(ui->spinBoxNombreCoeurs, &QSpinBox::valueChanged, this, &MainWindow::onRessourcesModifiees);
    connect(ui->timeEditTempsMaximal, &QTimeEdit::timeChanged, this, &MainWindow::onRessourcesModifiees);

    // Panneau Propriétés — Onglet 4 : Journal
    connect(ui->btnEffacerJournal, &QPushButton::clicked, this, &MainWindow::onEffacerJournal);

    // Modèle (ModeleElements)
    connect(m_modele, &ModeleElements::modeleModifie, this, &MainWindow::onModeleModifie);
    connect(m_modele, &ModeleElements::cycleDetecte, this, &MainWindow::onCycleDetecte);

    // Simulateur (adapter les noms de signaux à votre classe Simulateur)
    if (m_simulateur) {
        connect(m_simulateur, &Simulateur::elementMisAJour, this, &MainWindow::onSimulationMiseAJour);
        connect(m_simulateur, &Simulateur::etatSimulateurModifie, this, &MainWindow::mettreAJourActions);
        connect(m_simulateur, &Simulateur::tempsSimuleModifie, this, &MainWindow::onTempsSimuleModifie);
        connect(m_simulateur, &Simulateur::journalMisAJour, this, &MainWindow::onJournalMisAJour);
        connect(m_simulateur, &Simulateur::ressourcesInsuffisantes, this, &MainWindow::onRessourcesInsuffisantes);
    }
    connect(ui->actionRalentir, &QAction::triggered, this, &MainWindow::onActionRalentirTriggered);
    connect(ui->actionAccelerer, &QAction::triggered, this, &MainWindow::onActionAccelererTriggered);
    connect(ui->toolButtonFiltre, &QToolButton::triggered, this, &MainWindow::onToolButtonFiltreTriggered);
    connect(ui->actionExporterXML, &QAction::triggered, this, &MainWindow::onActionExporterXMLTriggered);

    connect(ui->lineEditRecherche, &QLineEdit::textChanged, this, [this](const QString& texte) {
        m_proxyFiltre->setFiltreTitre(texte);
        if (!texte.trimmed().isEmpty())
            ui->treeViewNavigation->expandAll();
    });
}

void MainWindow::chargerPreferences()
{
    QSettings settings;

    settings.beginGroup(QStringLiteral("Fenetre"));
    const QByteArray geometrie = settings.value(QStringLiteral("geometrie")).toByteArray();
    if (!geometrie.isEmpty()) {
        restoreGeometry(geometrie);
    }

    const QByteArray etatFenetre = settings.value(QStringLiteral("etat")).toByteArray();
    if (!etatFenetre.isEmpty()) {
        restoreState(etatFenetre);
    }

    const QByteArray etatSplitter = settings.value(QStringLiteral("splitter")).toByteArray();
    if (!etatSplitter.isEmpty()) {
        ui->splitterCentral->restoreState(etatSplitter);
    }

    const QByteArray etatHeaderArbre = settings.value(QStringLiteral("headerArbre")).toByteArray();
    if (!etatHeaderArbre.isEmpty()) {
        ui->treeViewNavigation->header()->restoreState(etatHeaderArbre);
    }
    settings.endGroup();

    // Visibilité des panneaux (les actions sont déjà connectées à setVisible dans mainwindow.ui)
    settings.beginGroup(QStringLiteral("Affichage"));
    ui->actionAfficherNavigation->setChecked(
        settings.value(QStringLiteral("navigation"), true).toBool());
    ui->actionAfficherVisualisation->setChecked(
        settings.value(QStringLiteral("visualisation"), true).toBool());
    ui->actionAfficherProprietes->setChecked(
        settings.value(QStringLiteral("proprietes"), true).toBool());
    ui->actionAfficherBarreOutils->setChecked(
        settings.value(QStringLiteral("barreOutils"), true).toBool());

    const int onglet = settings.value(QStringLiteral("ongletProprietes"), 0).toInt();
    if (onglet >= 0 && onglet < ui->tabWidgetProprietes->count()) {
        ui->tabWidgetProprietes->setCurrentIndex(onglet);
    }

    m_facteurZoom = std::clamp(
        settings.value(QStringLiteral("zoom"), 1.0).toDouble(), 0.25, 4.0);
    ui->graphicsViewVisualisation->resetTransform();
    ui->graphicsViewVisualisation->scale(m_facteurZoom, m_facteurZoom);
    settings.endGroup();
}

void MainWindow::sauvegarderPreferences()
{
    QSettings settings;

    settings.beginGroup(QStringLiteral("Fenetre"));
    settings.setValue(QStringLiteral("geometrie"), saveGeometry());
    settings.setValue(QStringLiteral("etat"), saveState());
    settings.setValue(QStringLiteral("splitter"), ui->splitterCentral->saveState());
    settings.setValue(QStringLiteral("headerArbre"), ui->treeViewNavigation->header()->saveState());
    settings.endGroup();

    settings.beginGroup(QStringLiteral("Affichage"));
    settings.setValue(QStringLiteral("navigation"), ui->actionAfficherNavigation->isChecked());
    settings.setValue(QStringLiteral("visualisation"), ui->actionAfficherVisualisation->isChecked());
    settings.setValue(QStringLiteral("proprietes"), ui->actionAfficherProprietes->isChecked());
    settings.setValue(QStringLiteral("barreOutils"), ui->actionAfficherBarreOutils->isChecked());
    settings.setValue(QStringLiteral("ongletProprietes"), ui->tabWidgetProprietes->currentIndex());
    settings.setValue(QStringLiteral("zoom"), m_facteurZoom);
    settings.endGroup();
}

void MainWindow::afficherProprietes(AbstractTache* element)
{
    m_blocageSignauxProprietes = true;

    // Bloque les signaux de tous les champs éditables pendant le remplissage
    const QSignalBlocker bTitre(ui->lineEditTitre);
    const QSignalBlocker bDesc(ui->plainTextDescription);
    const QSignalBlocker bEtat(ui->comboBoxEtat);
    const QSignalBlocker bEcheance(ui->dateTimeEcheance);
    const QSignalBlocker bCommande(ui->lineEditCommande);
    const QSignalBlocker bDuree(ui->timeEditDureePrevue);
    const QSignalBlocker bTypePlanif(ui->comboBoxTypePlanification);
    const QSignalBlocker bDateDebut(ui->dateTimeDebut);
    const QSignalBlocker bFreq(ui->timeEditFrequence);
    const QSignalBlocker bMachines(ui->spinBoxNombreMachines);
    const QSignalBlocker bCoeurs(ui->spinBoxNombreCoeurs);
    const QSignalBlocker bTempsMax(ui->timeEditTempsMaximal);

    if (!element)
    {
        ui->tabWidgetProprietes->setEnabled(false);

        ui->lineEditId->clear();
        ui->lineEditType->clear();
        ui->lineEditTitre->clear();
        ui->plainTextDescription->clear();
        ui->comboBoxEtat->setCurrentIndex(0);
        ui->dateTimeEcheance->setDateTime(QDateTime::currentDateTime());
        ui->progressBarProgression->setValue(0);
        ui->lineEditCommande->clear();
        ui->timeEditDureePrevue->setTime(QTime(0, 0, 0));
        ui->lineEditCodeRetour->clear();

        ui->comboBoxTypePlanification->setCurrentIndex(0);
        ui->dateTimeDebut->setDateTime(QDateTime::currentDateTime());
        ui->timeEditFrequence->setTime(QTime(0, 0, 0));
        ui->dateTimeProchaineExecution->setDateTime(QDateTime::currentDateTime());

        ui->spinBoxNombreMachines->setValue(1);
        ui->spinBoxNombreCoeurs->setValue(1);
        ui->timeEditTempsMaximal->setTime(QTime(0, 20, 0));

        rafraichirJournal(nullptr);
        m_blocageSignauxProprietes = false;
        return;
    }

    ui->tabWidgetProprietes->setEnabled(true);

    // --- Onglet 1 : Général (champs communs à AbstractTache) ---
    ui->lineEditId->setText(element->id());
    ui->lineEditType->setText(element->typeElement());
    ui->lineEditTitre->setText(element->titre());
    ui->plainTextDescription->setPlainText(element->description());
    ui->comboBoxEtat->setCurrentIndex(indexComboDepuisEtat(element->getEtat()));
    ui->dateTimeEcheance->setDateTime(element->echeance().isValid() ? element->echeance() : QDateTime::currentDateTime());
    ui->progressBarProgression->setValue(std::clamp(static_cast<int>(std::lround(element->getProgression())), 0, 100));

    // Champs spécifiques à une Tache (feuille)
    const auto* tache = dynamic_cast<const Tache*>(element);
    const bool estTache = (tache != nullptr);

    ui->lineEditCommande->setEnabled(estTache);
    ui->timeEditDureePrevue->setEnabled(estTache);
    ui->lineEditCodeRetour->setEnabled(estTache);

    if (estTache)
    {
        ui->lineEditCommande->setText(tache->commande());
        ui->timeEditDureePrevue->setTime(secondesVersQTime(dureeEnSecondes(tache->dureePrevue())));
        ui->lineEditCodeRetour->setText(tache->codeRetour() < 0 ? tr("Non exécutée") : QString::number(tache->codeRetour()));
    }
    else
    {
        ui->lineEditCommande->clear();
        ui->timeEditDureePrevue->setTime(QTime(0, 0, 0));
        ui->lineEditCodeRetour->setText(QStringLiteral("-"));
    }

    // --- Onglet 2 : Planification (présente sur tout AbstractTache) ---
    ui->tabPlanification->setEnabled(true);
    const Planification& planif = element->planification();
    const bool estRecurrente = (planif.gettype() == TypePlanification::RECURRENTE);

    ui->comboBoxTypePlanification->setCurrentIndex(estRecurrente ? 1 : 0);
    ui->dateTimeDebut->setDateTime(planif.getdateDebut().isValid() ? planif.getdateDebut() : QDateTime::currentDateTime());
    ui->timeEditFrequence->setTime(secondesVersQTime(dureeEnSecondes(planif.getfrequence())));
    ui->timeEditFrequence->setEnabled(estRecurrente);

    const QDateTime dateRef = (m_simulateur && m_simulateur->tempsSimule().isValid()) ? m_simulateur->tempsSimule() : QDateTime::currentDateTime();
    const QDateTime prochaine = planif.prochaineExecution(dateRef);
    ui->dateTimeProchaineExecution->setEnabled(prochaine.isValid());
    if (prochaine.isValid())
        ui->dateTimeProchaineExecution->setDateTime(prochaine);

    // --- Onglet 3 : Ressources (uniquement pour Tache) ---
    ui->tabRessources->setEnabled(estTache);
    if (estTache)
    {
        const Ressources& res = tache->ressources();
        ui->spinBoxNombreMachines->setValue(res.getNombreMachines());
        ui->spinBoxNombreCoeurs->setValue(res.getNombreCoeurs());
        ui->timeEditTempsMaximal->setTime(secondesVersQTime(dureeEnSecondes(res.getTempsMaximal())));
    }
    else
    {
        ui->spinBoxNombreMachines->setValue(1);
        ui->spinBoxNombreCoeurs->setValue(1);
        ui->timeEditTempsMaximal->setTime(QTime(0, 0, 0));
    }

    // --- Onglet 4 : Journal (uniquement pour Tache) ---
    ui->tabJournal->setEnabled(estTache);
    rafraichirJournal(element);

    m_blocageSignauxProprietes = false;
}

void MainWindow::rafraichirJournal(const AbstractTache* element)
{
    ui->tableWidgetJournal->setRowCount(0);

    const auto* tache = dynamic_cast<const Tache*>(element);
    if (!tache)
    {
        ui->btnEffacerJournal->setEnabled(false);
        return;
    }

    const QList<EntreeJournal>& entrees = tache->journal().getEntrees();
    ui->tableWidgetJournal->setRowCount(entrees.size());

    for (int i = 0; i < entrees.size(); ++i)
    {
        const EntreeJournal& entree = entrees.at(i);
        auto* itemHeure = new QTableWidgetItem(entree.heure.toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")));
        auto* itemMessage = new QTableWidgetItem(entree.message);

        ui->tableWidgetJournal->setItem(i, 0, itemHeure);
        ui->tableWidgetJournal->setItem(i, 1, itemMessage);
    }

    ui->btnEffacerJournal->setEnabled(!tache->journal().estVide());
    ui->tableWidgetJournal->scrollToBottom();
}

void MainWindow::rafraichirVisualisation()
{
    if (!m_sceneVisualisation)
        return;

    m_sceneVisualisation->clear();
    if (!m_modele)
        return;

    constexpr qreal largeurNoeud = 190.0;
    constexpr qreal hauteurNoeud = 66.0;
    constexpr qreal espacementX = 260.0;
    constexpr qreal espacementY = 90.0;

    QHash<const AbstractTache*, QRectF> rectangles;
    QVector<const Workflow*> workflows;
    qreal yCourant = 20.0;

    // Passe 1 : placement des nœuds, liens parent-enfant et liens séquentiels des chaînes
    auto dessinerNoeud = [&](auto&& self, const AbstractTache* elem, int profondeur) -> QRectF
    {
        const qreal x = 20.0 + profondeur * espacementX;
        const qreal y = yCourant;
        yCourant += espacementY;

        const QRectF rect(x, y, largeurNoeud, hauteurNoeud);
        rectangles.insert(elem, rect);

        const bool estSelectionne = (elem == m_elementSelectionne);
        QPen bordure(estSelectionne ? QColor(41, 128, 185) : QColor(127, 140, 141), estSelectionne ? 2.5 : 1.2);
        QBrush fond(couleurDepuisEtat(elem->getEtat()));

        auto* boite = m_sceneVisualisation->addRect(rect, bordure, fond);
        boite->setZValue(1.0);
        boite->setData(ROLE_ID_GRAPHIQUE, elem->id());

        // Titre, type et progression
        auto* texte = m_sceneVisualisation->addText(QStringLiteral("%1\n[%2] %3%").arg(elem->titre(), elem->typeElement(), QString::number(std::lround(elem->getProgression()))));
        QFont police = texte->font();
        police.setPointSize(9);
        police.setBold(estSelectionne);
        texte->setFont(police);
        texte->setTextWidth(largeurNoeud - 12.0);
        texte->setPos(x + 6.0, y + 4.0);
        texte->setZValue(2.0);

        // Mini barre de progression
        const QRectF fondBarre(x + 8.0, y + hauteurNoeud - 12.0, largeurNoeud - 16.0, 6.0);
        auto* itemFondBarre = m_sceneVisualisation->addRect(fondBarre, QPen(Qt::gray, 0.5), QBrush(Qt::white));
        itemFondBarre->setZValue(2.0);

        const qreal ratio = std::clamp(elem->getProgression() / 100.0, 0.0, 1.0);
        if (ratio > 0.0)
        {
            const QRectF remplissage(fondBarre.x(), fondBarre.y(), fondBarre.width() * ratio, fondBarre.height());
            auto* itemRemplissage = m_sceneVisualisation->addRect(remplissage, Qt::NoPen, QBrush(QColor(46, 204, 113)));
            itemRemplissage->setZValue(3.0);
        }

        // Parcours des enfants si l'élément est un conteneur
        if (const auto* composite = dynamic_cast<const TacheComposite*>(elem))
        {
            if (const auto* wf = dynamic_cast<const Workflow*>(elem))
                workflows.append(wf);

            const bool estChaine = (dynamic_cast<const ChaineTaches*>(elem) != nullptr);
            QRectF rectPrecedent;

            for (const auto& enfant : composite->enfants())
            {
                const QRectF rectEnfant = self(self, enfant.get(), profondeur + 1);

                // Lien hiérarchique parent -> enfant
                auto* lienParent = m_sceneVisualisation->addLine(rect.right(), rect.center().y(), rectEnfant.left(), rectEnfant.center().y(), QPen(QColor(149, 165, 166), 1.2, Qt::DashLine));
                lienParent->setZValue(0.0);

                // Lien séquentiel entre deux étapes consécutives d'une ChaineTaches
                if (estChaine && rectPrecedent.isValid())
                {
                    auto* lienSeq = m_sceneVisualisation->addLine(rectPrecedent.center().x(), rectPrecedent.bottom(), rectEnfant.center().x(), rectEnfant.top(), QPen(QColor(52, 73, 94), 1.8));
                    lienSeq->setZValue(4.0);
                }
                rectPrecedent = rectEnfant;
            }
        }

        return rect;
    };

    for (const auto& racine : m_modele->racines())
    {
        dessinerNoeud(dessinerNoeud, racine.get(), 0);
        yCourant += 16.0;
    }

    // Passe 2 : tracé des dépendances de tous les Workflow
    for (const Workflow* wf : workflows)
    {
        int rang = 0;
        for (const Dependance& dep : wf->dependances())
        {
            const auto itSource = rectangles.constFind(dep.source());
            const auto itDest = rectangles.constFind(dep.destination());
            if (itSource == rectangles.constEnd() || itDest == rectangles.constEnd())
                continue;

            dessinerFlecheDependance(m_sceneVisualisation, itSource.value(), itDest.value(), dep, rang++);
        }
    }

    const QRectF bornes = m_sceneVisualisation->itemsBoundingRect();
    m_sceneVisualisation->setSceneRect(bornes.adjusted(-30.0, -30.0, 40.0, 30.0));
}

void MainWindow::mettreAJourActions()
{
    const bool aSelection = (m_elementSelectionne != nullptr);
    const bool aElements = (m_modele && !m_modele->racines().empty());
    const bool simActive = (m_simulateur && m_simulateur->estActif());

    // Fichier
    ui->actionExporterJSON->setEnabled(aElements);

    // Édition (verrouillée pendant que la simulation tourne)
    ui->actionAnnuler->setEnabled(!simActive && m_pileAnnulation && m_pileAnnulation->canUndo());
    ui->actionRetablir->setEnabled(!simActive && m_pileAnnulation && m_pileAnnulation->canRedo());
    ui->actionRenommer->setEnabled(!simActive && aSelection);
    ui->actionSupprimer->setEnabled(!simActive && aSelection);

    // Ajouter
    ui->actionNouvelleTache->setEnabled(!simActive);
    ui->actionNouvelleChaine->setEnabled(!simActive);
    ui->actionNouveauWorkflow->setEnabled(!simActive);

    // Exécution
    const bool simEnPause = (m_simulateur && !simActive && m_simulateur->tempsSimule().isValid());
    ui->actionDemarrer->setEnabled(aElements && !simActive && !simEnPause);
    ui->actionSuspendre->setEnabled(simActive);
    ui->actionReprendre->setEnabled(simEnPause);
    ui->actionArreter->setEnabled(simActive || simEnPause);
    const double vitesseCourante = m_simulateur ? m_simulateur->vitesse() : VITESSE_MIN;
    ui->actionAccelerer->setEnabled(simActive && vitesseCourante < VITESSE_MAX);
    ui->actionRalentir->setEnabled(simActive && vitesseCourante > VITESSE_MIN);
}

void MainWindow::mettreAJourBarreEtat()
{
    int nbElements = 0;
    if (m_modele)
        for (const auto& racine : m_modele->racines())
            nbElements += compterElementsRecursif(racine.get());

    const QString nomProjet = m_cheminFichierCourant.isEmpty() ? tr("Nouveau projet") : QFileInfo(m_cheminFichierCourant).fileName();

    QString etatSim = tr("Simulation arrêtée");
    if (m_simulateur)
    {
        const QString horloge = m_simulateur->tempsSimule().isValid() ? m_simulateur->tempsSimule().toString(QStringLiteral("dd/MM/yyyy HH:mm:ss")) : tr("--");
        etatSim = m_simulateur->estActif()
                      ? tr("Simulation en cours (%1, x%2 | %3/%4 cœurs libres)")
                            .arg(horloge)
                            .arg(m_simulateur->vitesse(), 0, 'f', 1)
                            .arg(m_simulateur->coeursLibresTotaux())
                            .arg(m_simulateur->coeursTotaux())
                      : tr("Simulation à l'arrêt (%1)").arg(horloge);
    }

    ui->statusbar->showMessage(tr("%1  |  %2 élément(s)  |  %3  |  Zoom : %4%").arg(nomProjet).arg(nbElements).arg(etatSim).arg(static_cast<int>(std::lround(m_facteurZoom * 100.0))));
}

bool MainWindow::confirmerAbandonModifications()
{
    if (!m_estModifie)
        return true;

    const QMessageBox::StandardButton choix = QMessageBox::warning(this,
        tr("Modifications non enregistrées"),
        tr("Le projet contient des modifications non enregistrées.\n"
           "Voulez-vous les enregistrer avant de continuer ?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    if (choix == QMessageBox::Save)
    {
        onActionEnregistrerTriggered();
        // Si l'utilisateur a annulé la boîte de dialogue d'enregistrement, m_estModifie reste true
        return !m_estModifie;
    }

    return (choix == QMessageBox::Discard);
}

QModelIndex MainWindow::indexSourceCourant() const
{
    const QModelIndex indexVue = ui->treeViewNavigation->currentIndex();
    if (!indexVue.isValid())
        return QModelIndex();

    if (m_proxyFiltre)
        return m_proxyFiltre->mapToSource(indexVue);

    return indexVue;
}

void MainWindow::initialiserMenuFiltre() {
    m_menuFiltre = new QMenu(this);

    // --- Section Type ---
    m_menuFiltre->addSection(tr("Type d'élément"));
    const QStringList types = {
        QStringLiteral("Tâche"),
        QStringLiteral("Chaîne"),
        QStringLiteral("Workflow")
    };
    for (const QString& type : types)
    {
        QAction* action = m_menuFiltre->addAction(type);
        action->setCheckable(true);
        action->setData(type);
        m_actionsType.append(action);
        connect(action, &QAction::toggled, this, &MainWindow::onFiltresModifies);
    }

    // --- Section État ---
    m_menuFiltre->addSection(tr("État"));
    const QList<Etat> etats = {
        Etat::EN_ATTENTE,
        Etat::EN_COURS,
        Etat::REUSSIE,
        Etat::ECHOUEE,
        Etat::ANNULEE,
        Etat::IGNOREE
    };
    for (Etat etat : etats)
    {
        QAction* action = m_menuFiltre->addAction(etatVersChaine(etat));
        action->setCheckable(true);
        action->setData(QVariant::fromValue(etat));
        m_actionsEtat.append(action);
        connect(action, &QAction::toggled, this, &MainWindow::onFiltresModifies);
    }

    // --- Section Retard ---
    m_menuFiltre->addSeparator();
    m_actionEnRetard = m_menuFiltre->addAction(tr("En retard uniquement"));
    m_actionEnRetard->setCheckable(true);
    connect(m_actionEnRetard, &QAction::toggled, this, &MainWindow::onFiltresModifies);

    // --- Action de réinitialisation ---
    m_menuFiltre->addSeparator();
    QAction* actionReset = m_menuFiltre->addAction(tr("Réinitialiser les filtres"));
    connect(actionReset, &QAction::triggered, this, &MainWindow::onReinitialiserFiltres);

    // Attacher le menu au QToolButton
    ui->toolButtonFiltre->setMenu(m_menuFiltre);
    ui->toolButtonFiltre->setPopupMode(QToolButton::InstantPopup);
    mettreAJourBoutonFiltre();
}

void MainWindow::onFiltresModifies() {
    // 1. Collecter les types cochés
    QSet<QString> typesSelectionnes;
    for (const QAction* action : m_actionsType)
        if (action->isChecked())
            typesSelectionnes.insert(action->data().toString());

    // 2. Collecter les états cochés
    std::set<Etat> etatsSelectionnes;
    for (const QAction* action : m_actionsEtat)
        if (action->isChecked())
            etatsSelectionnes.insert(action->data().value<Etat>());

    // 3. Appliquer au proxy
    m_proxyFiltre->setTypesActifs(typesSelectionnes);
    m_proxyFiltre->setEtatsActifs(etatsSelectionnes);
    m_proxyFiltre->setUniquementEnRetard(m_actionEnRetard->isChecked());

    // Déplier l'arbre si un filtre est actif pour voir immédiatement les sous-tâches trouvées
    if (m_proxyFiltre->nombreFiltresActifs() > 0)
        ui->treeViewNavigation->expandAll();

    mettreAJourBoutonFiltre();
}

void MainWindow::onReinitialiserFiltres() {
    // Bloquer les signaux pour éviter de recalculer le filtre à chaque décochage
    for (QAction* action : m_actionsType)
    {
        QSignalBlocker bloqueur(action);
        action->setChecked(false);
    }
    for (QAction* action : m_actionsEtat)
    {
        QSignalBlocker bloqueur(action);
        action->setChecked(false);
    }
    {
        QSignalBlocker bloqueur(m_actionEnRetard);
        m_actionEnRetard->setChecked(false);
    }


    ui->lineEditRecherche->clear();

    m_proxyFiltre->reinitialiserFiltres();
    mettreAJourBoutonFiltre();
}

void MainWindow::mettreAJourBoutonFiltre() {
    const int nb = m_proxyFiltre->nombreFiltresActifs();
    if (nb > 0)
        ui->toolButtonFiltre->setText(tr("Filtres (%1)").arg(nb));
    else
        ui->toolButtonFiltre->setText(tr("Filtres"));
}

QString MainWindow::genererTitreUnique(const QString& prefixe) const {
    int numero = 1;
    QString candidat;
    do {
        candidat = QString("%1 %2").arg(prefixe).arg(numero++);
    } while (!m_modele->rechercher(candidat).isEmpty());
    return candidat;
}

void MainWindow::initialiserPanneauDependances() {
    // Remplissage fixe des conditions avec l'enum stocké dans userData
    ui->comboBoxDepCondition->clear();
    ui->comboBoxDepCondition->addItem(tr("Réussie (Succès)"), QVariant::fromValue(ConditionDependance::SUCCES));
    ui->comboBoxDepCondition->addItem(tr("Échouée (Échec)"), QVariant::fromValue(ConditionDependance::ECHEC));
    ui->comboBoxDepCondition->addItem(tr("Terminée (Fin)"), QVariant::fromValue(ConditionDependance::TERMINEE));

    // Configuration de la table des dépendances
    ui->tableWidgetDependances->setColumnCount(3);
    ui->tableWidgetDependances->setHorizontalHeaderLabels({tr("Source (attendue)"), tr("Condition"), tr("Destination (bloquée)")});
    ui->tableWidgetDependances->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidgetDependances->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableWidgetDependances->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableWidgetDependances->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    connect(ui->pushButtonAjouterDep, &QPushButton::clicked,
            this, &MainWindow::onAjouterDependance);
    connect(ui->pushButtonSupprimerDep, &QPushButton::clicked,
            this, &MainWindow::onSupprimerDependance);
    connect(ui->tableWidgetDependances, &QTableWidget::itemSelectionChanged,
            this, [this]() {
                ui->pushButtonSupprimerDep->setEnabled(
                    ui->tableWidgetDependances->currentRow() >= 0);
            });
}

Workflow* MainWindow::workflowCourant() const {
    if (!m_elementSelectionne)
        return nullptr;

    // 1. L'élément sélectionné est directement un Workflow
    if (auto* wf = dynamic_cast<Workflow*>(m_elementSelectionne))
        return wf;

    // 2. Ergonomie : si l'utilisateur sélectionne une tâche dans un Workflow,
    //    on affiche quand même les dépendances de son Workflow parent
    return dynamic_cast<Workflow*>(m_elementSelectionne->parent());
}

void MainWindow::mettreAJourPanneauDependances() {
    Workflow* wf = workflowCourant();

    ui->comboBoxDepSource->clear();
    ui->comboBoxDepDestination->clear();
    ui->tableWidgetDependances->setRowCount(0);

    const bool actif = (wf != nullptr);
    ui->comboBoxDepSource->setEnabled(actif);
    ui->comboBoxDepCondition->setEnabled(actif);
    ui->comboBoxDepDestination->setEnabled(actif);
    ui->tableWidgetDependances->setEnabled(actif);
    ui->pushButtonSupprimerDep->setEnabled(false);

    if (!wf)
    {
        ui->pushButtonAjouterDep->setEnabled(false);
        return;
    }

    // 1. Remplir les ComboBox avec les enfants du Workflow (on stocke leur ID en userData)
    for (const auto& enfant : wf->enfants())
    {
        ui->comboBoxDepSource->addItem(enfant->titre(), enfant->id());
        ui->comboBoxDepDestination->addItem(enfant->titre(), enfant->id());
    }

    // Il faut au moins 2 enfants pour créer une dépendance
    ui->pushButtonAjouterDep->setEnabled(wf->nombreEnfants() >= 2);

    // Si une sous-tâche du workflow est sélectionnée, la pré-sélectionner comme destination
    if (m_elementSelectionne && m_elementSelectionne != wf)
    {
        const int idx = ui->comboBoxDepDestination->findData(m_elementSelectionne->id());
        if (idx >= 0)
            ui->comboBoxDepDestination->setCurrentIndex(idx);
    }

    // 2. Remplir le tableau des dépendances existantes
    const auto& deps = wf->dependances();
    ui->tableWidgetDependances->setRowCount(static_cast<int>(deps.size()));

    for (int row = 0; row < static_cast<int>(deps.size()); ++row)
    {
        const Dependance& dep = deps[static_cast<std::size_t>(row)];

        auto* itemSrc = new QTableWidgetItem(dep.source()->titre());
        auto* itemCond = new QTableWidgetItem(conditionVersChaine(dep.condition()));
        auto* itemDst = new QTableWidgetItem(dep.destination()->titre());

        // Stocker les UUIDs pour retrouver les éléments sans risque de pointeur pendant
        itemSrc->setData(Qt::UserRole, dep.source()->id());
        itemDst->setData(Qt::UserRole, dep.destination()->id());

        ui->tableWidgetDependances->setItem(row, 0, itemSrc);
        ui->tableWidgetDependances->setItem(row, 1, itemCond);
        ui->tableWidgetDependances->setItem(row, 2, itemDst);
    }
}
void MainWindow::onToolButtonFiltreTriggered(QAction * /*arg1*/)
{

}


void MainWindow::onActionAccelererTriggered()
{
    if (!m_simulateur || !m_simulateur->estActif())
        return;

    const double nouvelleVitesse = std::min(m_simulateur->vitesse() * FACTEUR_VITESSE, VITESSE_MAX);
    m_simulateur->setVitesse(nouvelleVitesse);

    mettreAJourActions();
    mettreAJourBarreEtat();
}

void MainWindow::onActionRalentirTriggered()
{
    if (!m_simulateur || !m_simulateur->estActif())
        return;

    const double nouvelleVitesse = std::max(m_simulateur->vitesse() / FACTEUR_VITESSE, VITESSE_MIN);
    m_simulateur->setVitesse(nouvelleVitesse);

    mettreAJourActions();
    mettreAJourBarreEtat();
}

bool MainWindow::eventFilter(QObject* obj, QEvent* event)
{
    // 1. Clic gauche dans le vide du QTreeView -> désélection complète
    if (obj == ui->treeViewNavigation->viewport() &&
        event->type() == QEvent::MouseButtonPress)
    {
        auto* mouseEvent = static_cast<QMouseEvent*>(event);
        if (mouseEvent->button() == Qt::LeftButton)
        {
            const QModelIndex idx = ui->treeViewNavigation->indexAt(mouseEvent->position().toPoint());
            if (!idx.isValid())
                deselectionnerTout();
        }
    }

    // 2. Clic gauche dans le QGraphicsView -> sélection d'un élément ou clic dans le vide
    if (obj == ui->graphicsViewVisualisation->viewport())
    {
        if (event->type() == QEvent::MouseButtonPress)
        {
            auto* mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() == Qt::LeftButton)
            {
                m_clicVisuEnCours = true;
                m_posClicVisu = mouseEvent->position().toPoint();
            }
        }
        else if (event->type() == QEvent::MouseButtonRelease)
        {
            auto* mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() == Qt::LeftButton && m_clicVisuEnCours)
            {
                m_clicVisuEnCours = false;
                const QPoint posRelache = mouseEvent->position().toPoint();

                // Si la souris a bougé, c'est un déplacement de la vue (ScrollHandDrag) : on ne touche pas à la sélection
                if ((posRelache - m_posClicVisu).manhattanLength() < QApplication::startDragDistance())
                {
                    AbstractTache* cible = nullptr;
                    const QList<QGraphicsItem*> itemsSousCurseur = ui->graphicsViewVisualisation->items(posRelache);
                    for (QGraphicsItem* item : itemsSousCurseur)
                    {
                        const QVariant idVar = item->data(ROLE_ID_GRAPHIQUE);
                        if (idVar.isValid() && m_modele)
                        {
                            cible = m_modele->trouverParId(idVar.toString());
                            break;
                        }
                    }

                    if (cible)
                        selectionnerElement(cible);
                    else
                        deselectionnerTout();
                }
            }
        }
    }

    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::deselectionnerTout()
{
    if (QItemSelectionModel* selection = ui->treeViewNavigation->selectionModel())
    {
        selection->clearSelection();
        // Indispensable : clearSelection() seul laisse currentIndex() sur l'ancien élément
        selection->setCurrentIndex(QModelIndex(), QItemSelectionModel::Clear);
    }

    // Sécurité si l'élément sélectionné était masqué par un filtre dans l'arbre
    if (m_elementSelectionne != nullptr)
    {
        m_elementSelectionne = nullptr;
        afficherProprietes(nullptr);
        rafraichirVisualisation();
        mettreAJourActions();
        mettreAJourPanneauDependances();
    }
}

void MainWindow::selectionnerElement(AbstractTache* element)
{
    if (!element || !m_modele)
    {
        deselectionnerTout();
        return;
    }

    const QModelIndex indexSource = m_modele->indexDepuisElement(element, ModeleElements::ColTitre);
    const QModelIndex indexVue = (m_proxyFiltre && indexSource.isValid()) ? m_proxyFiltre->mapFromSource(indexSource) : indexSource;

    if (indexVue.isValid())
    {
        // Déplie les conteneurs parents pour rendre la ligne visible dans le QTreeView
        for (QModelIndex p = indexVue.parent(); p.isValid(); p = p.parent())
            ui->treeViewNavigation->expand(p);

        if (QItemSelectionModel* selection = ui->treeViewNavigation->selectionModel())
        {
            selection->setCurrentIndex(indexVue, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        }
        ui->treeViewNavigation->scrollTo(indexVue);
    }
    else
    {
        // Élément présent dans la scène mais actuellement masqué dans l'arbre par un filtre
        if (QItemSelectionModel* selection = ui->treeViewNavigation->selectionModel())
        {
            selection->clearSelection();
            selection->setCurrentIndex(QModelIndex(), QItemSelectionModel::Clear);
        }
        m_elementSelectionne = element;
        afficherProprietes(m_elementSelectionne);
        rafraichirVisualisation();
        mettreAJourActions();
        mettreAJourPanneauDependances();
    }
}