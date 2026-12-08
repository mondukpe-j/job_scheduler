#ifndef CHAINETACHES_H
#define CHAINETACHES_H

/**
 * @file ChaineTaches.h
 * @brief Conteneur exécutant ses éléments enfants de manière séquentielle.
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include "tachecomposite.h"

/**
 * @class ChaineTaches
 * @brief Exécute les sous-éléments les uns à la suite des autres dans l'ordre de la liste.
 */
class ChaineTaches : public TacheComposite {
public:
    using TacheComposite::TacheComposite;
    ~ChaineTaches() override = default;

    bool peutDemarrerEnfant(const AbstractTache* enfant) const override;
    AbstractTache* prochaineTacheAExecuter() const;
    QString typeElement() const override;
};

#endif // CHAINETACHES_H
