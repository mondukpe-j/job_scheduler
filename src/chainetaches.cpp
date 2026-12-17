#include "chainetaches.h"

/**
 * @file chainetaches.cpp
 * @brief Implémentation de la classe ChaineTaches.
 * @author ASSOGBA Jean-Marie
 */

bool ChaineTaches::peutDemarrerEnfant(const AbstractTache* enfant) const {
    // un enfant peut démarrer si tous les enfants précédents ont réussi
    int index = indexDeEnfant(enfant);
    //verififcation si l'enfant est dans la liste
    if (index == -1) {
        return false; // l'enfant n'est pas dans la liste
    }
    for (int i = 0; i < index; ++i) {
        if (m_enfants[i]->getEtat() != Etat::REUSSIE) {
            return false; // un enfant précédent n'a pas (encore) réussi donc la suite n'est pas lancée
        }
    }
    return true;
}

AbstractTache* ChaineTaches::prochaineTacheAExecuter() const {
    for (const auto& enfant : m_enfants) {
        if (enfant->getEtat() == Etat::EN_ATTENTE) {
            return enfant.get(); // retourne le premier enfant non terminé
        }
    }
    return nullptr; // tous les enfants sont terminés
}

QString ChaineTaches::typeElement() const {
    return QStringLiteral("Chaîne");
}
