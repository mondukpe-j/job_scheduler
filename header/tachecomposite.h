#ifndef TACHECOMPOSITE_H
#define TACHECOMPOSITE_H
#pragma once
/**
 * @file TacheComposite.h
 * @brief Classe abstraite regroupant plusieurs sous-éléments (Composite).
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include "abstracttache.h"
#include <memory>
#include <vector>

/**
 * @class TacheComposite
 * @brief Conteneur abstrait possédant une liste ordonnée d'éléments enfants.
 */
class TacheComposite : public AbstractTache {
public:
    /**
     * @brief Reprend les constructeurs de AbstractTache (titre, description, échéance, id).
     */
    using AbstractTache::AbstractTache;
    /**
     * @brief Destructeur : détruit aussi tous les enfants.
     */
    ~TacheComposite() override = default;

    /**
     * @brief Ajoute un élément à la fin de la tâche composite.
     * @details Le conteneur devient propriétaire de l'élément et en devient le parent.
     *          Un pointeur nul est ignoré.
     * @param tache La tâche à ajouter.
     */
    virtual void ajouterElement(std::unique_ptr<AbstractTache> tache);
    /**
     * @brief Supprime un élément de la tâche composite.
     * @param tache La tâche à supprimer.
     * @return true si la tâche a été supprimée, false sinon.
     */
    virtual bool supprimerElement(AbstractTache* tache);
    /**
     * @brief Supprime un élément de la tâche composite par son ID.
     * @param id L'ID de la tâche à supprimer.
     * @return true si la tâche a été supprimée, false sinon.
     */
    bool supprimerElementParId(const QString& id);
    /**
     * @brief Retourne le nombre d'enfants de la tâche composite.
     * @return Le nombre d'enfants de la tâche composite.
     */
    int nombreEnfants() const;
    /**
     * @brief Retourne l'enfant à l'index spécifié.
     * @param index L'index de l'enfant à retourner.
     * @return L'enfant à l'index spécifié, ou nullptr si l'index est invalide.
     */
    AbstractTache* enfantAt(int index) const;
    /**
     * @brief Retourne l'index de l'enfant spécifié.
     * @param tache La tâche dont l'index doit être retourné.
     * @return L'index de la tâche, ou -1 si la tâche n'est pas trouvée.
     */
    int indexDeEnfant(const AbstractTache* tache) const;
    /**
     * @brief Retourne la liste des enfants de la tâche composite.
     * @return La liste des enfants de la tâche composite.
     */
    const std::vector<std::unique_ptr<AbstractTache>>& enfants() const;

    /**
     * @brief Indique si un enfant donné est autorisé à démarrer selon la logique du conteneur.
     * @param enfant La tâche enfant à vérifier.
     * @return true si l'enfant peut démarrer, false sinon.
     */
    virtual bool peutDemarrerEnfant(const AbstractTache* enfant) const = 0;
    /**
     * @brief Retourne la progression de la tâche composite.
     * @return La moyenne de la progression des enfants, en pourcentage (0 si aucun enfant).
     */
    double getProgression() const override;
    /**
     * @brief Annule la tâche composite et tous ses enfants (état ANNULEE).
     */
    void annuler() override;

protected:
    std::vector<std::unique_ptr<AbstractTache>> m_enfants;
};

#endif // TACHECOMPOSITE_H
