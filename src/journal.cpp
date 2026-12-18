#include "journal.h"

/**
 * @file Journal.cpp
 * @brief Implémentation de la classe Journal.
 * @author ASSOGBA Jean-Marie
 */

 
void Journal::ajouterEntree(const QString& message, const QDateTime& heure) {
    listEntrees.append({heure, message});
}

void Journal::vider() {
    listEntrees.clear(); // clear supprime  tous les elements de la  liste
}

const QList<EntreeJournal>& Journal::getEntrees() const {
    return listEntrees;
}
QString Journal::texteComplet() const {
    QString texte;
    for (const auto& entree : listEntrees) {
        texte += entree.heure.toString("yyyy-MM-dd hh:mm:ss") + " - " + entree.message + "\n";
    }
    return texte;
}

bool Journal::estVide() const {
    return listEntrees.isEmpty();
}
