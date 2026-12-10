#include "journal.h"

/**
 * @file Journal.cpp
 * @brief Implémentation de la classe Journal.
 * @author ASSOGBA Jean-Marie
 */

 
/**
 * @brief Ajoute une entrée au journal avec un message et une heure.
 * @param message Le message à ajouter.
 * @param heure L'heure de l'entrée (par défaut, l'heure actuelle).
 */
void Journal::ajouterEntree(const QString& message, const QDateTime& heure) {
    listEntrees.append({heure, message});
}

/**
 * @brief Vide le journal.
 */
void Journal::vider() {
    listEntrees.clear(); // clear supprime  tous les elements de la  liste
}

/**
 * @brief Retourne la liste des entrées du journal.
 * @return La liste des entrées du journal.
 */
const QList<EntreeJournal>& Journal::getEntrees() const {
    return listEntrees;
}
/**
 * @brief Retourne le texte complet du journal.
 * @return Le texte complet du journal.
 */
QString Journal::texteComplet() const {
    QString texte;
    for (const auto& entree : listEntrees) {
        texte += entree.heure.toString("yyyy-MM-dd hh:mm:ss") + " - " + entree.message + "\n";
    }
    return texte;
}

/**
 * @brief Vérifie si le journal est vide.
 * @return true si le journal est vide, false sinon.
 */
bool Journal::estVide() const {
    return listEntrees.isEmpty();
}
