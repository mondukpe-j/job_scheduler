/**
 * @file simulateur.cpp
 * @brief Implémentation du moteur de simulation temporelle.
 * @author BARRO Lamine
 */

#include "simulateur.h"

#include "abstracttache.h"
#include "modeleelements.h"
#include "planification.h"
#include "ressources.h"
#include "tache.h"
#include "tachecomposite.h"
#include "Types.h"

#include <QFile>
#include <QTextStream>
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <type_traits>

namespace {

qint64 dureeEnSecondes(Duration d)
{
    return static_cast<qint64>(d.count());
}

Duration secondesEnDuree(qint64 secondes)
{
    if constexpr (std::is_arithmetic_v<Duration>)
        return static_cast<Duration>(secondes);
    else
        return Duration(secondes);
}

bool estEtatTerminal(Etat etat)
{
    return etat == Etat::REUSSIE || etat == Etat::ECHOUEE || etat == Etat::ANNULEE || etat == Etat::IGNOREE;
}

void reinitialiserRecursif(AbstractTache* element, Simulateur* sim)
{
    if (!element)
        return;

    element->setEtat(Etat::EN_ATTENTE);
    element->planification().reinitExec();

    if (auto* tache = dynamic_cast<Tache*>(element))
    {
        tache->reinitialiserExecution();
        tache->setCodeRetour(-1);
    }
    else if (auto* composite = dynamic_cast<TacheComposite*>(element))
        for (const auto& enfant : composite->enfants())
            reinitialiserRecursif(enfant.get(), sim);

    emit sim->elementMisAJour(element);
}

void ecrireRapportRecursif(const AbstractTache* element, QTextStream& flux, int niveau)
{
    if (!element)
        return;

    const QString indent(niveau * 2, QLatin1Char(' '));
    flux << indent << "- [" << element->typeElement() << "] "
         << element->titre() << " (ID: " << element->id() << ")"
         << " | État: " << etatVersChaine(element->getEtat())
         << " | Progression: " << static_cast<int>(std::lround(element->getProgression())) << "%\n";

    if (const auto* tache = dynamic_cast<const Tache*>(element)) {
        flux << indent << "  Commande: " << (tache->commande().isEmpty() ? "-" : tache->commande())
             << " | Code retour: " << tache->codeRetour() << "\n";

        if (!tache->journal().estVide())
        {
            flux << indent << "  Journal:\n";
            for (const EntreeJournal& entree : tache->journal().getEntrees())
            {
                flux << indent << "    ["
                     << entree.heure.toString(QStringLiteral("dd/MM/yyyy HH:mm:ss"))
                     << "] " << entree.message << "\n";
            }
        }
    }
    else if (const auto* composite = dynamic_cast<const TacheComposite*>(element))
        for (const auto& enfant : composite->enfants())
            ecrireRapportRecursif(enfant.get(), flux, niveau + 1);
}

bool simulerTacheImmediatement(Tache* tache, const QDateTime& horodatage, const std::function<void(Tache*, const QString&)>& journaliser)
{
    if (!tache)
        return false;

    const QString cmd = tache->commande().trimmed();
    journaliser(tache, QObject::tr("Exécution simulée de la tâche « %1 ».").arg(tache->titre()));

    tache->setEtat(Etat::EN_COURS);
    const Duration prevue = tache->dureePrevue();
    const qint64 secsPrevue = dureeEnSecondes(prevue);
    const qint64 secsMax = dureeEnSecondes(tache->ressources().getTempsMaximal());

    if (secsMax > 0 && secsPrevue > secsMax)
    {
        tache->avancerExecution(secondesEnDuree(secsMax));
        tache->setCodeRetour(124);
        tache->setEtat(Etat::ECHOUEE);
        tache->planification().saveExecution();
        journaliser(tache, QObject::tr("Échec : temps maximal dépassé (%1 s).").arg(secsMax));
        return false;
    }

    tache->avancerExecution(prevue);

    // Convention pratique pour tester les dépendances sur échec
    const bool echecSimule = cmd.startsWith(QStringLiteral("fail"), Qt::CaseInsensitive) || cmd.compare(QStringLiteral("false"), Qt::CaseInsensitive) == 0;

    if (echecSimule)
    {
        tache->setCodeRetour(1);
        tache->setEtat(Etat::ECHOUEE);
        journaliser(tache, QObject::tr("Tâche terminée en échec (code retour : 1)."));
    }
    else
    {
        tache->setCodeRetour(0);
        tache->setEtat(Etat::REUSSIE);
        journaliser(tache, QObject::tr("Tâche terminée avec succès (code retour : 0)."));
    }

    Q_UNUSED(horodatage);
    tache->planification().saveExecution();
    return !echecSimule;
}

} // namespace

Simulateur::Simulateur(ModeleElements* modele, QObject* parent)
    : QObject(parent)
    , m_coeursLibresParMachine(1, 1)
    , m_tempsSimule() // Reste invalide jusqu'au premier démarrage (permet de distinguer arrêt et pause)
    , m_vitesse(1.0)
    , m_actif(false)
    , m_modele(modele)
    , m_timer(new QTimer(this))
{
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &Simulateur::surTickTimer);
}

Simulateur::~Simulateur()
{
    if (m_timer && m_timer->isActive())
        m_timer->stop();
}

QDateTime Simulateur::tempsSimule() const
{
    return m_tempsSimule;
}

double Simulateur::vitesse() const
{
    return m_vitesse;
}

bool Simulateur::estActif() const
{
    return m_actif;
}

void Simulateur::demarrer()
{
    if (m_actif || !m_modele)
        return;

    if (m_modele->contientCycle())
        return;

    // Premier démarrage (ou redémarrage après arrêt) : aligne l'horloge sur l'instant courant
    if (!m_tempsSimule.isValid())
    {
        reinitialiserRessources();
        m_erreurRessourcesEnAttente.clear();
        m_tempsSimule = QDateTime::currentDateTime();
        emit tempsSimuleModifie(m_tempsSimule);
    }

    m_actif = true;
    m_timer->start();
    emit etatSimulateurModifie(true);

    // Passe initiale à delta = 0 pour démarrer immédiatement les tâches déjà dues
    avancerTemps(secondesEnDuree(0));
}

void Simulateur::mettreEnPause()
{
    if (!m_actif)
        return;

    m_timer->stop();
    m_actif = false;
    emit etatSimulateurModifie(false);
}

void Simulateur::arreter()
{
    if (m_timer->isActive())
        m_timer->stop();

    m_actif = false;
    m_tempsSimule = QDateTime();
    m_erreurRessourcesEnAttente.clear();
    reinitialiserRessources();

    if (m_modele)
        for (const auto& racine : m_modele->racines())
            reinitialiserRecursif(racine.get(), this);

    emit tempsSimuleModifie(m_tempsSimule);
    emit etatSimulateurModifie(false);
}

void Simulateur::setVitesse(double vitesse)
{
    if (vitesse <= 0.0)
        return;

    m_vitesse = std::clamp(vitesse, 0.1, 3600.0);

    // Si vitesse < 1.0, on allonge l'intervalle du timer pour avancer par pas entiers de 1 s ;
    // si vitesse >= 1.0, on garde un tick par seconde et on multiplie le delta simulé.
    if (m_vitesse < 1.0)
        m_timer->setInterval(static_cast<int>(std::lround(1000.0 / m_vitesse)));
    else
        m_timer->setInterval(1000);
}

void Simulateur::avancerTemps(Duration duree)
{
    const qint64 deltaSecs = dureeEnSecondes(duree);
    if (deltaSecs < 0 || !m_modele)
        return;

    if (!m_tempsSimule.isValid())
        m_tempsSimule = QDateTime::currentDateTime();

    if (deltaSecs > 0)
        m_tempsSimule = m_tempsSimule.addSecs(deltaSecs);
    emit tempsSimuleModifie(m_tempsSimule);

    m_erreurRessourcesEnAttente.clear();
    for (const auto& racine : m_modele->racines())
    {
        avancerElementRecursif(racine.get(), duree);
        if (!m_erreurRessourcesEnAttente.isEmpty())
            break;
    }

    // Arrêt propre après la fin du parcours récursif pour éviter toute réentrance avec QMessageBox
    if (!m_erreurRessourcesEnAttente.isEmpty())
    {
        const QString message = m_erreurRessourcesEnAttente;
        arreter();
        emit ressourcesInsuffisantes(message);
    }
}

void Simulateur::simulerExecution(AbstractTache* element)
{
    if (!element)
        return;

    if (!m_tempsSimule.isValid())
    {
        m_tempsSimule = QDateTime::currentDateTime();
        emit tempsSimuleModifie(m_tempsSimule);
    }

    auto journaliser = [this](Tache* t, const QString& msg)
    {
        t->journal().ajouterEntree(msg, m_tempsSimule);
        if (!t->journal().estVide())
            emit journalMisAJour(t->id(), t->journal().getEntrees().last());
    };

    if (auto* tache = dynamic_cast<Tache*>(element))
    {
        simulerTacheImmediatement(tache, m_tempsSimule, journaliser);
        emit elementMisAJour(tache);
        return;
    }

    if (auto* composite = dynamic_cast<TacheComposite*>(element)) {
        composite->setEtat(Etat::EN_COURS);
        emit elementMisAJour(composite);

        // Exécute les enfants par passes successives tant que certains deviennent démarrables
        // (gère à la fois les ChaineTaches et les graphes de dépendances des Workflow)
        bool progressionEffectuee = true;
        while (progressionEffectuee)
        {
            progressionEffectuee = false;
            for (const auto& enfant : composite->enfants())
            {
                AbstractTache* e = enfant.get();
                if (e->getEtat() == Etat::EN_ATTENTE && composite->peutDemarrerEnfant(e))
                {
                    simulerExecution(e);
                    progressionEffectuee = true;
                }
            }
        }

        bool auMoinsUnEchec = false;
        bool auMoinsUneReussite = false;
        for (const auto& enfant : composite->enfants())
        {
            const Etat etatEnfant = enfant->getEtat();
            if (etatEnfant == Etat::ECHOUEE)
                auMoinsUnEchec = true;
            else if (etatEnfant == Etat::REUSSIE)
                auMoinsUneReussite = true;
            else if (etatEnfant == Etat::EN_ATTENTE)
            {
                // Enfant bloqué par une condition de dépendance jamais satisfaite
                enfant->setEtat(Etat::IGNOREE);
                emit elementMisAJour(enfant.get());
            }
        }

        if (auMoinsUnEchec)
            composite->setEtat(Etat::ECHOUEE);
        else if (auMoinsUneReussite || composite->nombreEnfants() == 0)
            composite->setEtat(Etat::REUSSIE);
        else
            composite->setEtat(Etat::IGNOREE);

        composite->planification().saveExecution();
        emit elementMisAJour(composite);
    }
}

bool Simulateur::enregistrer(const QString& cheminFichier) const
{
    if (cheminFichier.isEmpty() || !m_modele)
        return false;

    QFile fichier(cheminFichier);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream flux(&fichier);
    flux << "=== Rapport de simulation ===\n";
    flux << "Temps simulé : "
         << (m_tempsSimule.isValid()
                 ? m_tempsSimule.toString(QStringLiteral("dd/MM/yyyy HH:mm:ss"))
                 : QStringLiteral("Non démarré"))
         << "\n";
    flux << "Vitesse      : x" << m_vitesse << "\n";
    flux << "Actif        : " << (m_actif ? "Oui" : "Non") << "\n\n";

    for (const auto& racine : m_modele->racines())
        ecrireRapportRecursif(racine.get(), flux, 0);

    return true;
}

void Simulateur::surTickTimer()
{
    if (!m_actif)
        return;

    const qint64 deltaSecs = (m_vitesse >= 1.0) ? std::max<qint64>(1, static_cast<qint64>(std::lround(m_vitesse))) : 1;

    avancerTemps(secondesEnDuree(deltaSecs));
}

void Simulateur::avancerElementRecursif(AbstractTache* element, Duration delta)
{
    if (!element || !m_erreurRessourcesEnAttente.isEmpty())
        return;

    const Etat etatInitial = element->getEtat();
    if (etatInitial == Etat::ANNULEE || etatInitial == Etat::IGNOREE)
        return;

    auto parentAutorise = [element]() -> bool {
        TacheComposite* p = element->parent();
        return (p == nullptr) || p->peutDemarrerEnfant(element);
    };

    auto journaliser = [this](Tache* t, const QString& msg) {
        t->journal().ajouterEntree(msg, m_tempsSimule);
        if (!t->journal().estVide())
            emit journalMisAJour(t->id(), t->journal().getEntrees().last());
    };

    // --- Cas 1 : Tâche feuille ---
    if (auto* tache = dynamic_cast<Tache*>(element))
    {
        Planification& planif = tache->planification();

        auto tenterDemarrage = [&](const QString& messageDemarrage) {
            QString msgErreur;
            if (!verifierCapaciteCluster(tache, msgErreur))
            {
                journaliser(tache, msgErreur);
                m_erreurRessourcesEnAttente = msgErreur;
                return;
            }

            if (!allouerRessources(tache))
            {
                // Par défaut : la tâche reste EN_ATTENTE jusqu'à libération de ressources par d'autres tâches.
                // m_erreurRessourcesEnAttente = tr("Ressources libres insuffisantes pour lancer « %1 » en parallèle "
                //                                  "(%2 cœur(s) libre(s) sur %3).")
                //                                   .arg(tache->titre()).arg(coeursLibresTotaux()).arg(coeursTotaux());
                // journaliser(tache, m_erreurRessourcesEnAttente);
                return;
            }

            tache->reinitialiserExecution();
            tache->setCodeRetour(-1);
            tache->setEtat(Etat::EN_COURS);
            journaliser(tache, messageDemarrage);
            emit elementMisAJour(tache);
        };

        // Relance d'une tâche récurrente déjà réussie lorsqu'une nouvelle occurrence est due
        if (etatInitial == Etat::REUSSIE &&
            planif.gettype() == TypePlanification::RECURRENTE &&
            !planif.estTerminee() &&
            planif.estDue(m_tempsSimule) &&
            parentAutorise())
        {
            tenterDemarrage(tr("Nouvelle exécution récurrente (#%1) de « %2 » (%3 machine(s), %4 cœur(s)).")
                                .arg(planif.getNbExecutions() + 1)
                                .arg(tache->titre())
                                .arg(tache->ressources().getNombreMachines())
                                .arg(tache->ressources().getNombreCoeurs()));
            return;
        }

        if (etatInitial == Etat::EN_ATTENTE)
        {
            if (!planif.estTerminee() && planif.estDue(m_tempsSimule) && tache->peutDemarrer() && parentAutorise())
            {
                tenterDemarrage(tr("Démarrage de la tâche « %1 » (%2 machine(s), %3 cœur(s)).")
                                    .arg(tache->titre())
                                    .arg(tache->ressources().getNombreMachines())
                                    .arg(tache->ressources().getNombreCoeurs()));
            }
            return;
        }

        if (etatInitial == Etat::EN_COURS && dureeEnSecondes(delta) > 0)
        {
            tache->avancerExecution(delta);

            const qint64 secsEcoulees = dureeEnSecondes(tache->dureeEcoulee());
            const qint64 secsPrevues = dureeEnSecondes(tache->dureePrevue());
            const qint64 secsMax = dureeEnSecondes(tache->ressources().getTempsMaximal());

            if (secsMax > 0 && secsEcoulees > secsMax && secsEcoulees < secsPrevues)
            {
                libererRessources(tache);
                tache->setCodeRetour(124);
                tache->setEtat(Etat::ECHOUEE);
                planif.saveExecution();
                journaliser(tache, tr("Échec : temps maximal autorisé dépassé (%1 s).").arg(secsMax));
            }
            else if (secsEcoulees >= secsPrevues || tache->getProgression() >= 100.0)
            {
                libererRessources(tache);
                const QString cmd = tache->commande().trimmed();
                const bool echecSimule = cmd.startsWith(QStringLiteral("fail"), Qt::CaseInsensitive) ||
                                         cmd.compare(QStringLiteral("false"), Qt::CaseInsensitive) == 0;

                if (echecSimule)
                {
                    tache->setCodeRetour(1);
                    tache->setEtat(Etat::ECHOUEE);
                    journaliser(tache, tr("Tâche terminée en échec (code retour : 1)."));
                }
                else
                {
                    tache->setCodeRetour(0);
                    tache->setEtat(Etat::REUSSIE);
                    journaliser(tache, tr("Tâche terminée avec succès (code retour : 0)."));
                }
                planif.saveExecution();
            }

            emit elementMisAJour(tache);
        }
        return;
    }

    // --- Cas 2 : Conteneur (ChaineTaches ou Workflow) ---
    if (auto* composite = dynamic_cast<TacheComposite*>(element))
    {
        Planification& planif = composite->planification();

        if (etatInitial == Etat::EN_ATTENTE)
        {
            if (!planif.estTerminee() && planif.estDue(m_tempsSimule) && composite->peutDemarrer() && parentAutorise())
            {
                if (composite->nombreEnfants() == 0)
                {
                    composite->setEtat(Etat::REUSSIE);
                    planif.saveExecution();
                    emit elementMisAJour(composite);
                    return;
                }
                composite->setEtat(Etat::EN_COURS);
                emit elementMisAJour(composite);
            }
            else
                return;
        }

        if (composite->getEtat() == Etat::EN_COURS)
        {
            for (const auto& enfant : composite->enfants())
            {
                avancerElementRecursif(enfant.get(), delta);
                if (!m_erreurRessourcesEnAttente.isEmpty())
                    return;
            }

            // Détection d'un conteneur bloqué : plus aucun enfant ne peut changer d'état
            // (ex. condition ECHEC alors que la source a réussi, ou chaîne arrêtée par un échec)
            bool unEnfantPeutEncoreAvancer = false;
            for (const auto& enfant : composite->enfants())
            {
                const Etat e = enfant->getEtat();
                if (e == Etat::EN_COURS || (e == Etat::EN_ATTENTE && composite->peutDemarrerEnfant(enfant.get())))
                {
                    unEnfantPeutEncoreAvancer = true;
                    break;
                }
            }

            if (!unEnfantPeutEncoreAvancer)
            {
                for (const auto& enfant : composite->enfants())
                {
                    if (enfant->getEtat() == Etat::EN_ATTENTE)
                    {
                        enfant->setEtat(Etat::IGNOREE);
                        emit elementMisAJour(enfant.get());
                    }
                }
            }

            // Synthèse de l'état global du conteneur à partir de ses enfants
            bool tousTerminaux = true;
            bool auMoinsUnEchec = false;
            bool tousAnnules = true;
            bool tousIgnores = true;

            for (const auto& enfant : composite->enfants())
            {
                const Etat e = enfant->getEtat();
                if (!estEtatTerminal(e))
                    tousTerminaux = false;

                if (e == Etat::ECHOUEE)
                    auMoinsUnEchec = true;

                if (e != Etat::ANNULEE)
                    tousAnnules = false;

                if (e != Etat::IGNOREE)
                    tousIgnores = false;
            }

            if (tousTerminaux && composite->nombreEnfants() > 0) {
                if (auMoinsUnEchec)
                    composite->setEtat(Etat::ECHOUEE);
                else if (tousAnnules)
                    composite->setEtat(Etat::ANNULEE);
                else if (tousIgnores)
                    composite->setEtat(Etat::IGNOREE);
                else
                    composite->setEtat(Etat::REUSSIE);

                planif.saveExecution();
            }

            emit elementMisAJour(composite);
        }
    }
}

void Simulateur::configurerRessources(int nombreMachines, int coeursParMachine)
{
    m_nbMachinesTotal = std::max(1, nombreMachines);
    m_coeursParMachine = std::max(1, coeursParMachine);
    reinitialiserRessources();
}

int Simulateur::nombreMachines() const
{
    return m_nbMachinesTotal;
}

int Simulateur::coeursParMachine() const
{
    return m_coeursParMachine;
}

int Simulateur::coeursTotaux() const
{
    return m_nbMachinesTotal * m_coeursParMachine;
}

int Simulateur::coeursLibresTotaux() const
{
    return std::accumulate(m_coeursLibresParMachine.begin(), m_coeursLibresParMachine.end(), 0);
}

void Simulateur::reinitialiserRessources()
{
    m_allocations.clear();
    m_coeursLibresParMachine.assign(static_cast<std::size_t>(m_nbMachinesTotal), m_coeursParMachine);
}

bool Simulateur::verifierCapaciteCluster(const Tache* tache, QString& messageErreur) const
{
    if (!tache)
        return true;

    const int reqMachines = tache->ressources().getNombreMachines();
    const int reqCoeurs = tache->ressources().getNombreCoeurs();

    if (reqMachines > m_nbMachinesTotal)
    {
        messageErreur = tr("Ressources insuffisantes pour la tâche « %1 » : "
                           "%2 machine(s) demandée(s), mais le cluster n'en possède que %3.")
                            .arg(tache->titre())
                            .arg(reqMachines)
                            .arg(m_nbMachinesTotal);
        return false;
    }

    const qint64 maxCoeursPourTache = static_cast<qint64>(reqMachines) * m_coeursParMachine;
    if (reqCoeurs > maxCoeursPourTache)
    {
        messageErreur = tr("Ressources insuffisantes pour la tâche « %1 » : "
                           "%2 cœur(s) demandé(s) sur %3 machine(s), mais la capacité maximale "
                           "est de %4 cœur(s) (%5 cœur(s) par machine).")
                            .arg(tache->titre())
                            .arg(reqCoeurs)
                            .arg(reqMachines)
                            .arg(maxCoeursPourTache)
                            .arg(m_coeursParMachine);
        return false;
    }

    return true;
}

bool Simulateur::allouerRessources(const Tache* tache)
{
    if (!tache)
        return false;

    if (m_allocations.contains(tache))
        return true;

    const int reqMachines = tache->ressources().getNombreMachines();
    const int reqCoeurs = tache->ressources().getNombreCoeurs();

    // 1. Collecte des machines disposant d'au moins 1 cœur libre
    std::vector<int> candidates;
    candidates.reserve(m_coeursLibresParMachine.size());
    for (int i = 0; i < static_cast<int>(m_coeursLibresParMachine.size()); ++i)
    {
        if (m_coeursLibresParMachine[static_cast<std::size_t>(i)] > 0)
            candidates.push_back(i);
    }

    if (static_cast<int>(candidates.size()) < reqMachines)
        return false;

    // 2. Tri par nombre de cœurs libres décroissant pour limiter la fragmentation
    std::sort(candidates.begin(), candidates.end(), [this](int a, int b) {
        return m_coeursLibresParMachine[static_cast<std::size_t>(a)] > m_coeursLibresParMachine[static_cast<std::size_t>(b)];
    });

    // 3. Vérifie que les reqMachines meilleures machines suffisent à fournir reqCoeurs
    qint64 sommeLibres = 0;
    for (int i = 0; i < reqMachines; ++i)
        sommeLibres += m_coeursLibresParMachine[static_cast<std::size_t>(candidates[static_cast<std::size_t>(i)])];

    if (sommeLibres < reqCoeurs)
        return false;

    // 4. Répartition des cœurs sur les reqMachines choisies
    QVector<QPair<int, int>> allocation;
    allocation.reserve(reqMachines);

    int reste = reqCoeurs;
    for (int i = 0; i < reqMachines; ++i)
    {
        const int idxMachine = candidates[static_cast<std::size_t>(i)];
        const int pris = (reste > 0) ? 1 : 0; // Garantit au moins 1 cœur par machine tant que reste > 0
        allocation.append({idxMachine, pris});
        reste -= pris;
    }

    for (int i = 0; i < reqMachines && reste > 0; ++i)
    {
        const int idxMachine = allocation[i].first;
        const int capaciteRestante = m_coeursLibresParMachine[static_cast<std::size_t>(idxMachine)] - allocation[i].second;
        const int ajout = std::min(reste, capaciteRestante);
        allocation[i].second += ajout;
        reste -= ajout;
    }

    // 5. Validation effective de la réservation
    std::for_each(allocation.begin(), allocation.end(), [this](const auto& paire) {
        const auto& [idxMachine, coeursPris] = paire;
        m_coeursLibresParMachine[static_cast<std::size_t>(idxMachine)] -= coeursPris;
    });

    m_allocations.insert(tache, allocation);
    return true;
}

void Simulateur::libererRessources(const Tache* tache)
{
    auto it = m_allocations.find(tache);
    if (it == m_allocations.end())
        return;

    std::for_each(it.value().begin(), it.value().end(), [this](const auto& paire) {
    const auto& [idxMachine, coeursPris] = paire;

    if (idxMachine >= 0 && idxMachine < static_cast<int>(m_coeursLibresParMachine.size()))
      m_coeursLibresParMachine[static_cast<std::size_t>(idxMachine)] += coeursPris;
    });

    m_allocations.erase(it);
}