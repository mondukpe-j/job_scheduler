#ifndef DEPENDANCE_H
#define DEPENDANCE_H

/**
 * @file Dependance.h
 * @brief Lien orienté de dépendance entre deux éléments d'un workflow.
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include "Types.h"

class AbstractTache;

/**
 * @class Dependance
 * @brief Exprime que destination attend source selon une ConditionDependance.
 */
class Dependance {
public:
    /**
     * @brief Constructeur de la dépendance.
     * @param source La tâche source.
     * @param destination La tâche destination.
     * @param condition La condition de la dépendance.
     */
    Dependance(const AbstractTache* source,
               const AbstractTache* destination,
               ConditionDependance condition = ConditionDependance::SUCCES);
    /**
     * @brief Retourne la condition de la dépendance.
     * @return La condition de la dépendance.
     */
    ConditionDependance condition() const;
    /**
     * @brief Définit la condition de la dépendance.
     * @param condition La condition de la dépendance.
     */
    void setCondition(ConditionDependance condition);

    /**
     * @brief Retourne la tâche source.
     * @return La tâche source.
     */
    const AbstractTache* source() const;
    /**
     * @brief Retourne la tâche destination.
     * @return La tâche destination.
     */
    const AbstractTache* destination() const;

    /**
     * @brief Vérifie si l'état actuel de la source satisfait la condition.
     * @return true si SUCCES et source REUSSIE, ECHEC et source ECHOUEE, ou TERMINEE et source REUSSIE ou ECHOUEE ;
     *         false sinon (source nulle ou annulée comprise).
     */
    bool estSatisfaite() const;

private:
    ConditionDependance m_condition;
    const AbstractTache* m_source;      // Non-propriétaire
    const AbstractTache* m_destination; // Non-propriétaire
};
#endif // DEPENDANCE_H
