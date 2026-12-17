#include "dependance.h"
#include "abstracttache.h"

/**
 * @file dependance.cpp
 * @brief Implémentation de la classe Dependance.
 * @author ASSOGBA Jean-Marie
 */

Dependance::Dependance(const AbstractTache* source,
                       const AbstractTache* destination,
                       ConditionDependance condition)
    : m_condition(condition), m_source(source), m_destination(destination) {}

ConditionDependance Dependance::condition() const {
    return m_condition;
}

void Dependance::setCondition(ConditionDependance condition) {
    m_condition = condition;
}

const AbstractTache* Dependance::source() const {
    return m_source;
}

const AbstractTache* Dependance::destination() const {
    return m_destination;
}

bool Dependance::estSatisfaite() const {
    if (!m_source) {
        return false; // pas de source, donc pas satisfaite
    }

    // si la source est annulee  ou  ignoreee ,  la destination ne demarre pas 
    switch (m_condition) {
        case ConditionDependance::SUCCES:
            return m_source->getEtat() == Etat::REUSSIE;
        case ConditionDependance::ECHEC:
            return m_source->getEtat() == Etat::ECHOUEE;
        case ConditionDependance::TERMINEE:
            return m_source->getEtat() == Etat::REUSSIE || m_source->getEtat() == Etat::ECHOUEE;
        default:
            return false; // condition inconnue
    }

    /*petit  recap 

        | en cours | réussie | échouée | annulée
SUCCES    |    non   |   oui   |   non   |   non
ECHEC     |    non   |   non   |   oui   |   non
TERMINEE  |    non   |   oui   |   oui   |   non
source nulle -> non
    */
}
