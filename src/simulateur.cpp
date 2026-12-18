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

    const bool etaitActif = m_actif;
    m_actif = false;
    m_tempsSimule = QDateTime();

    if (m_modele)
        for (const auto& racine : m_modele->racines())
            reinitialiserRecursif(racine.get(), this);

    emit tempsSimuleModifie(m_tempsSimule);
    if (etaitActif)
        emit etatSimulateurModifie(false);
    else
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

    for (const auto& racine : m_modele->racines())
        avancerElementRecursif(racine.get(), duree);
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
    if (!element)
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

        // Relance d'une tâche récurrente déjà réussie lorsqu'une nouvelle occurrence est due
        if (etatInitial == Etat::REUSSIE && planif.gettype() == TypePlanification::RECURRENTE && !planif.estTerminee() && planif.estDue(m_tempsSimule) && parentAutorise())
        {
            tache->reinitialiserExecution();
            tache->setCodeRetour(-1);
            tache->setEtat(Etat::EN_COURS);
            journaliser(tache, tr("Nouvelle exécution récurrente (#%1) de « %2 ».").arg(planif.getNbExecutions() + 1).arg(tache->titre()));
            emit elementMisAJour(tache);
            return;
        }

        if (etatInitial == Etat::EN_ATTENTE)
        {
            if (!planif.estTerminee() && planif.estDue(m_tempsSimule) && tache->peutDemarrer() && parentAutorise())
            {
                tache->setEtat(Etat::EN_COURS);
                tache->setCodeRetour(-1);
                journaliser(tache, tr("Démarrage de la tâche « %1 ».").arg(tache->titre()));
                emit elementMisAJour(tache);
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
                tache->setCodeRetour(124);
                tache->setEtat(Etat::ECHOUEE);
                planif.saveExecution();
                journaliser(tache, tr("Échec : temps maximal autorisé dépassé (%1 s).").arg(secsMax));
            }
            else if (secsEcoulees >= secsPrevues || tache->getProgression() >= 100.0)
            {
                const QString cmd = tache->commande().trimmed();
                const bool echecSimule = cmd.startsWith(QStringLiteral("fail"), Qt::CaseInsensitive) || cmd.compare(QStringLiteral("false"), Qt::CaseInsensitive) == 0;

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
                avancerElementRecursif(enfant.get(), delta);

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