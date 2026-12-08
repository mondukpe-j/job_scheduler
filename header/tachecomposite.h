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
    using AbstractTache::AbstractTache;
    ~TacheComposite() override = default;

    virtual void ajouterElement(std::unique_ptr<AbstractTache> tache);
    virtual bool supprimerElement(AbstractTache* tache);
    bool supprimerElementParId(const QString& id);

    int nombreEnfants() const;
    AbstractTache* enfantAt(int index) const;
    int indexDeEnfant(const AbstractTache* tache) const;
    const std::vector<std::unique_ptr<AbstractTache>>& enfants() const;

    /**
     * @brief Indique si un enfant donné est autorisé à démarrer selon la logique du conteneur.
     */
    virtual bool peutDemarrerEnfant(const AbstractTache* enfant) const = 0;

    double getProgression() const override;
    void annuler() override;

protected:
    std::vector<std::unique_ptr<AbstractTache>> m_enfants;
};

#endif // TACHECOMPOSITE_H
