#ifndef SIMULATEUR_H
#define SIMULATEUR_H

/**
 * @file simulateur.h
 * @brief Moteur de simulation temporelle des éléments du modèle.
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include "journal.h"
#include "Types.h"
#include <QDateTime>
#include <QObject>
#include <QPointer>

class AbstractTache;
class Tache;
class ModeleElements;
class QTimer;

/**
 * @class Simulateur
 * @brief Pilote l'horloge simulée, l'avancement temporel des tâches/composites et la journalisation.
 *
 * Observe un ModeleElements via un QPointer non-propriétaire et utilise un QTimer interne
 * pour faire progresser le temps simulé selon un facteur de vitesse configurable.
 */
class Simulateur : public QObject {
    Q_OBJECT

public:
    /**
     * @brief Construit le simulateur attaché à un modèle donné.
     *
     * Initialise le timer à 1000 ms, la vitesse à 1.0, l'état à inactif et l'horloge simulée à invalide
     * (permettant de distinguer un arrêt complet d'une mise en pause).
     * @param modele Modèle métier observé pendant la simulation.
     * @param parent Objet QObject parent.
     */
    explicit Simulateur(ModeleElements* modele, QObject* parent = nullptr);

    /**
     * @brief Destructeur arrêtant le timer interne s'il est encore actif.
     */
    ~Simulateur() override;

    /**
     * @brief Retourne l'horodatage courant de l'horloge simulée.
     * @return QDateTime simulé, ou QDateTime invalide si la simulation est à l'arrêt.
     */
    QDateTime tempsSimule() const;

    /**
     * @brief Retourne le facteur multiplicateur de vitesse actuel de la simulation.
     * @return Vitesse courante (comprise entre 0.1 et 3600.0).
     */
    double vitesse() const;

    /**
     * @brief Indique si la simulation est actuellement en cours d'exécution.
     * @return true si le simulateur est actif, false s'il est en pause ou arrêté.
     */
    bool estActif() const;

    /**
     * @brief Exporte un rapport textuel complet de la simulation courante et des journaux dans un fichier.
     * @param cheminFichier Chemin du fichier texte de sortie.
     * @return true si l'écriture a réussi, false en cas d'erreur d'ouverture ou d'absence de modèle.
     */
    bool enregistrer(const QString& cheminFichier) const;

    /**
     * @brief Configure les ressources matérielles du cluster avant une simulation.
     * @param nombreMachines Nombre total de machines disponibles (>= 1).
     * @param coeursParMachine Nombre de cœurs identique sur chaque machine (>= 1).
     */
    void configurerRessources(int nombreMachines, int coeursParMachine);

    /** @brief Retourne le nombre total de machines configurées. */
    int nombreMachines() const;

    /** @brief Retourne le nombre de cœurs par machine. */
    int coeursParMachine() const;

    /** @brief Retourne la capacité totale du cluster en cœurs (machines * cœurs/machine). */
    int coeursTotaux() const;

    /** @brief Retourne le nombre total de cœurs actuellement libres sur l'ensemble des machines. */
    int coeursLibresTotaux() const;

public slots:
    /**
     * @brief Démarre ou reprend la simulation temporelle.
     *
     * Sans effet si la simulation est déjà active, si aucun modèle n'est lié ou si un cycle existe.
     * Aligne m_tempsSimule sur l'instant courant lors d'un premier démarrage, lance le timer,
     * émet etatSimulateurModifie(true) et effectue une passe initiale à delta nul.
     */
    void demarrer();

    /**
     * @brief Met la simulation en pause sans réinitialiser l'horloge simulée ni l'état des tâches.
     */
    void mettreEnPause();

    /**
     * @brief Arrête complètement la simulation et réinitialise récursivement tous les éléments du modèle.
     *
     * Stoppe le timer, invalide m_tempsSimule, remet chaque élément à Etat::EN_ATTENTE (avec
     * réinitialisation de l'exécution, du code retour à -1 et de la planification) puis émet les signaux d'état.
     */
    void arreter();

    /**
     * @brief Modifie le facteur de vitesse de la simulation (borné entre 0.1 et 3600.0).
     *
     * Pour une vitesse inférieure à 1.0, l'intervalle du timer est allongé (1000 / vitesse ms) ;
     * pour une vitesse supérieure ou égale à 1.0, l'intervalle reste à 1000 ms et le pas simulé est multiplié.
     * @param vitesse Nouvelle vitesse strictement positive.
     */
    void setVitesse(double vitesse);

    /**
     * @brief Fait avancer manuellement l'horloge simulée d'une durée donnée et met à jour toute l'arborescence.
     * @param duree Durée positive ou nulle à ajouter au temps simulé.
     */
    void avancerTemps(Duration duree);

    /**
     * @brief Simule immédiatement et intégralement l'exécution d'une tâche ou d'un conteneur composite.
     *
     * Prend en compte la limite tempsMaximal (échec avec code 124), la convention d'échec simulé
     * (commande commençant par "fail" ou égale à "false", code 1), les dépendances/chaînes et
     * le passage à Etat::IGNOREE des sous-éléments bloqués.
     * @param element Élément à exécuter immédiatement.
     */
    void simulerExecution(AbstractTache* element);

signals:
    /**
     * @brief Signal émis lorsque l'horloge simulée change ou est réinitialisée.
     * @param nouveauTemps Nouvel horodatage simulé (invalide après un arrêt).
     */
    void tempsSimuleModifie(const QDateTime& nouveauTemps);

    /**
     * @brief Signal émis lorsque le simulateur démarre, se met en pause ou s'arrête.
     * @param actif true si la simulation tourne, false sinon.
     */
    void etatSimulateurModifie(bool actif);

    /**
     * @brief Signal émis dès que l'état ou la progression d'un élément est modifié par la simulation.
     * @param element Pointeur non-propriétaire vers l'élément mis à jour.
     */
    void elementMisAJour(AbstractTache* element);

    /**
     * @brief Signal émis lorsqu'une nouvelle entrée est ajoutée au journal d'une tâche.
     * @param idTache Identifiant UUID de la tâche concernée.
     * @param entree Entrée de journal nouvellement créée.
     */
    void journalMisAJour(const QString& idTache, const EntreeJournal& entree);

    /**
     * @brief Signal émis lorsque la simulation s'arrête faute de ressources suffisantes.
     * @param message Détail explicatif destiné à l'utilisateur.
     */
    void ressourcesInsuffisantes(const QString& message);

private slots:
    /**
     * @brief Slot appelé à chaque expiration de m_timer pour faire progresser la simulation d'un pas.
     */
    void surTickTimer();

private:
    /**
     * @brief Fait progresser récursivement un élément (tâche feuille ou composite) sur un intervalle delta.
     *
     * Gère le déclenchement selon la planification et les règles du conteneur parent, la relance
     * des tâches récurrentes, le dépassement du temps maximal, l'échec simulé, la détection des
     * enfants bloqués (passés à IGNOREE) et la synthèse de l'état global des composites.
     * @param element Élément à traiter.
     * @param delta Durée simulée écoulée depuis le tick précédent.
     */
    void avancerElementRecursif(AbstractTache* element, Duration delta);

    /** @brief Vérifie si la tâche peut théoriquement tenir sur le cluster configuré. */
    bool verifierCapaciteCluster(const Tache* tache, QString& messageErreur) const;

    /** @brief Tente de réserver les machines et cœurs demandés par la tâche. */
    bool allouerRessources(const Tache* tache);

    /** @brief Libère les machines et cœurs précédemment réservés par la tâche. */
    void libererRessources(const Tache* tache);

    /** @brief Réinitialise toutes les allocations et remet chaque machine à pleine capacité. */
    void reinitialiserRessources();

    int m_nbMachinesTotal = 1;                             /**< Nombre total de machines du cluster. */
    int m_coeursParMachine = 1;                            /**< Nombre de cœurs disponibles sur chaque machine. */
    std::vector<int> m_coeursLibresParMachine;             /**< Cœurs libres courants pour chaque machine. */
    QHash<const Tache*, QVector<QPair<int, int>>> m_allocations; /**< Allocations actives : tâche -> liste (indexMachine, coeurs). */
    QString m_erreurRessourcesEnAttente;

    QDateTime m_tempsSimule;           /**< Horloge simulée courante (invalide lorsque la simulation est arrêtée). */
    double m_vitesse = 1.0;            /**< Facteur d'accélération de la simulation (par défaut x1.0). */
    bool m_actif = false;              /**< Indique si le timer de simulation est en cours d'exécution. */
    QPointer<ModeleElements> m_modele; /**< Pointeur observateur sûr (non-propriétaire) vers le modèle simulé. */
    QTimer* m_timer = nullptr;         /**< Timer périodique interne pilotant les ticks (détenu par QObject). */
};

#endif // SIMULATEUR_H