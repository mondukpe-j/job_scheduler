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
    Dependance(const AbstractTache* source,
               const AbstractTache* destination,
               ConditionDependance condition = ConditionDependance::SUCCES);

    ConditionDependance condition() const;
    void setCondition(ConditionDependance condition);

    const AbstractTache* source() const;
    const AbstractTache* destination() const;

    /**
     * @brief Vérifie si l'état actuel de la source satisfait la condition.
     */
    bool estSatisfaite() const;

private:
    ConditionDependance m_condition;
    const AbstractTache* m_source;      // Non-propriétaire
    const AbstractTache* m_destination; // Non-propriétaire
};
#endif // DEPENDANCE_H
