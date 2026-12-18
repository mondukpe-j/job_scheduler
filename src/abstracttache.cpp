#include "abstracttache.h"
#include <QUuid> // pour  des identifiants uniques de tâches

/**
 * @file abstracttache.cpp
 * @brief Implémentation de la classe AbstractTache.
 * @author ASSOGBA Jean-Marie
 */

//constructeur

AbstractTache::AbstractTache(const QString& titre,
                           const QString& description,
                           const QDateTime& echeance,
                           const QString& id)
{
    
    if (!id.isEmpty()) {
        m_id = id; // Utiliser l'identifiant fourni si non vide
    } else {
        m_id = QUuid::createUuid().toString(QUuid::WithoutBraces); // Générer un identifiant unique si non fourni
    }
    setTitre(titre);
    m_description = description;
    m_echeance = echeance;
}






// getters et  setters 

QString AbstractTache::id() const {
    return m_id;
}

QString AbstractTache::titre() const {
    return m_titre;
}

bool AbstractTache::setTitre(const QString& titre) {
    if (titre.trimmed().isEmpty()) {
        return false; // titre vide refusé : m_titre garde sa valeur (par défaut "Tâche sans titre")
    }
    m_titre = titre;
    return true;
}

QString AbstractTache::description() const {
    return m_description;
}

void AbstractTache::setDescription(const QString& description) {
    m_description = description;
}

QDateTime AbstractTache::echeance() const {
    return m_echeance;
}

void AbstractTache::setEcheance(const QDateTime& echeance) {
    m_echeance = echeance;
}

Etat AbstractTache::getEtat() const {
    return m_etat;
}

void AbstractTache::setEtat(Etat etat) {
    m_etat = etat;
}

const Planification& AbstractTache::planification() const {
    return m_planification;
}

Planification& AbstractTache::planification() {
    return m_planification;
}

void AbstractTache::setPlanification(const Planification& planification) {
    m_planification = planification;
}

bool AbstractTache::estEnRetard(const QDateTime& dateRef) const {
    // En retard : l'échéance dépassée et la tâche pas encore terminée (en attente ou en cours)
    const bool pasTerminee = (m_etat == Etat::EN_ATTENTE || m_etat == Etat::EN_COURS);
    return pasTerminee && m_echeance.isValid() && m_echeance < dateRef;
}

TacheComposite* AbstractTache::parent() const {
    return m_parent;
}

void AbstractTache::setParent(TacheComposite* parent) {
    m_parent = parent;
}

void AbstractTache::annuler() {
    setEtat(Etat::ANNULEE);
}

bool AbstractTache::peutDemarrer() const {
    return m_etat == Etat::EN_ATTENTE;
}

