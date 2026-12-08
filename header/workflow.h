#ifndef WORKFLOW_H
#define WORKFLOW_H

/**
 * @file Workflow.h
 * @brief Conteneur à exécution parallèle gouvernée par un graphe de dépendances.
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include "dependance.h"
#include "tachecomposite.h"
#include <vector>

/**
 * @class Workflow
 * @brief Orchestre des éléments pouvant s'exécuter en parallèle ou s'attendre via des dépendances.
 */
class Workflow : public TacheComposite {
public:
    using TacheComposite::TacheComposite;
    ~Workflow() override = default;

    bool supprimerElement(AbstractTache* tache) override;

    /**
     * @brief Ajoute une dépendance si elle ne crée pas de cycle dans le workflow.
     * @return true si ajoutée, false si invalide ou génératrice de cycle.
     */
    bool ajouterDependance(const Dependance& dependance);
    bool supprimerDependance(const AbstractTache* source, const AbstractTache* destination);
    void nettoyerDependancesDe(const AbstractTache* tache);

    const std::vector<Dependance>& dependances() const;

    /**
     * @brief Détecte la présence d'un cycle par parcours en profondeur (DFS 3 couleurs).
     */
    bool contientCycle() const;

    bool peutDemarrerEnfant(const AbstractTache* enfant) const override;
    QString typeElement() const override;

private:
    std::vector<Dependance> m_dependances;
};
#endif // WORKFLOW_H
