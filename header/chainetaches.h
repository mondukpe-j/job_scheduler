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
    /**
     * @brief Reprend les constructeurs de TacheComposite (titre, description, échéance, id).
     */
    using TacheComposite::TacheComposite;
    /**
     * @brief Destructeur de la chaîne de tâches.
     */
    ~ChaineTaches() override = default;
    /**
     * @brief Vérifie si l'enfant peut démarrer : tous les enfants qui le précèdent doivent être REUSSIE.
     * @param enfant La tâche enfant.
     * @return true si l'enfant peut démarrer, false sinon (ou s'il n'est pas un enfant de la chaîne).
     */
    bool peutDemarrerEnfant(const AbstractTache* enfant) const override;
    /**
     * @brief Retourne la prochaine tâche à exécuter.
     * @return La prochaine tâche à exécuter.
     */
    AbstractTache* prochaineTacheAExecuter() const;
    /**
     * @brief Retourne le type de l'élément.
     * @return Le type de l'élément.
     */
    QString typeElement() const override;
};

#endif // CHAINETACHES_H
