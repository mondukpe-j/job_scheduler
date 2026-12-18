#ifndef WORKFLOW_H
#define WORKFLOW_H

/**
 * @file workflow.h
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
    /**
     * @brief Reprend les constructeurs de TacheComposite (titre, description, échéance, id).
     */
    using TacheComposite::TacheComposite;
    /**
     * @brief Destructeur : détruit aussi tous les enfants.
     */
    ~Workflow() override = default;
    /**
     * @brief Supprime un élément du workflow.
     * @param tache La tâche à supprimer.
     * @return true si la tâche a été supprimée, false sinon.
     */
    bool supprimerElement(AbstractTache* tache) override;

    /**
     * @brief Ajoute une dépendance si elle ne crée pas de cycle dans le workflow.
     * @param dependance La dépendance à ajouter (source et destination doivent être des enfants directs du workflow).
     * @return true si ajoutée, false si invalide ou génératrice de cycle.
     */
    bool ajouterDependance(const Dependance& dependance);
    /**
     * @brief Supprime une dépendance du workflow.
     * @param source La tâche source.
     * @param destination La tâche destination.
     * @return true si la dépendance a été supprimée, false sinon.
     */
    bool supprimerDependance(const AbstractTache* source, const AbstractTache* destination);
    /**
     * @brief Nettoie les dépendances liées à une tâche.
     * @param tache La tâche dont les dépendances doivent être nettoyées.
     */
    void nettoyerDependancesDe(const AbstractTache* tache);
    /**
     * @brief Retourne les dépendances du workflow.
     * @return Les dépendances du workflow.
     */
    const std::vector<Dependance>& dependances() const;

    /**
     * @brief Détecte la présence d'un cycle par parcours en profondeur (DFS 3 couleurs).
     * @return true s'il y a un cycle, false sinon.
     */
    bool contientCycle() const;

    /**
     * @brief Vérifie si l'enfant peut démarrer : toutes ses dépendances entrantes doivent être satisfaites.
     * @param enfant La tâche enfant.
     * @return true si l'enfant peut démarrer, false sinon (ou s'il n'est pas un enfant du workflow).
     */
    bool peutDemarrerEnfant(const AbstractTache* enfant) const override;
    /**
     * @brief Retourne le type de l'élément.
     * @return Le type de l'élément.
     */
    QString typeElement() const override;

private:
    std::vector<Dependance> m_dependances;
};
#endif // WORKFLOW_H
