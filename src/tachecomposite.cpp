#include "tachecomposite.h"

#include <algorithm>

/**
 * @file tachecomposite.cpp
 * @brief Implémentation de la classe TacheComposite.
 * @author ASSOGBA Jean-Marie
 */

void TacheComposite::ajouterElement(std::unique_ptr<AbstractTache> tache) {
    if (!tache) {
        return; // pointeur null refusé
    }
    tache->setParent(this);    // on assigne le parent  qui est his
    m_enfants.push_back(std::move(tache));  // on ajoute la tache à la liste des enfants
}

bool TacheComposite::supprimerElement(AbstractTache* tache) {
    auto it = std::find_if(m_enfants.begin(), m_enfants.end(),
                           [tache](const std::unique_ptr<AbstractTache>& enfant) {
                               return enfant.get() == tache;
                           });
    if (it != m_enfants.end()) {
        m_enfants.erase(it); // on suprime l'enfant si il  est rouvé
        return true;
    }
    return false;
}

bool TacheComposite::supprimerElementParId(const QString& id) {
    auto it = std::find_if(m_enfants.begin(), m_enfants.end(),
                           [&id](const std::unique_ptr<AbstractTache>& tache) {
                               return tache->id() == id;
                           });
    if (it != m_enfants.end()) {
        return supprimerElement(it->get()); // appel  à  supprimerElement
    }
    return false;
}

int TacheComposite::nombreEnfants() const {
    return static_cast<int>(m_enfants.size());
}

AbstractTache* TacheComposite::enfantAt(int index) const {
    if (index < 0 || index >= nombreEnfants()) {
        return nullptr;
    }
    return m_enfants[index].get();
}

int TacheComposite::indexDeEnfant(const AbstractTache* tache) const {
    for (int i = 0; i < nombreEnfants(); ++i) {
        if (m_enfants[i].get() == tache) {
            return i;
        }
    }
    return -1; // ce  n'est pas un enfant 
}

const std::vector<std::unique_ptr<AbstractTache>>& TacheComposite::enfants() const {
    return m_enfants;
}

double TacheComposite::getProgression() const {
    if (m_enfants.empty()) {
        return 0.0;
    }

    double totalProgression = 0.0;
    for (const auto& enfant : m_enfants) {
        totalProgression += enfant->getProgression();
    }
    //on  fait  la  moyenne de la progression de tous les enfants
    return totalProgression / m_enfants.size();
}

void TacheComposite::annuler() {
    AbstractTache::annuler(); // le composite lui-même passe à ANNULEE ,  different  d'un element  annule
    for (auto& enfant : m_enfants) {
        enfant->annuler();
    }
}
