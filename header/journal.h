#ifndef JOURNAL_H
#define JOURNAL_H

/**
 * @file Journal.h
 * @brief Gestion de l'historique d'exécution d'une tâche.
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include <QDateTime>
#include <QList>
#include <QString>

/**
 * @struct EntreeJournal
 * @brief Représente une ligne horodatée du journal d'exécution.
 */
struct EntreeJournal {
    QDateTime heure;
    QString message;
};

/**
 * @class Journal
 * @brief Stocke les messages horodatés produits lors de la simulation d'une tâche.
 */
class Journal {
public:
    Journal() = default;

    void ajouterEntree(const QString& message,
                       const QDateTime& heure = QDateTime::currentDateTime());
    void vider();

    const QList<EntreeJournal>& entrees() const;
    QString texteComplet() const;
    bool estVide() const;

private:
    QList<EntreeJournal> m_entrees;
};

#endif // JOURNAL_H
