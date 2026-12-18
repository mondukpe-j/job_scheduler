#ifndef JOURNAL_H
#define JOURNAL_H

/**
 * @file journal.h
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
    Journal() = default; // Constructeur par défaut qui initialise la liste d'entrées à vide

    /**
     * @brief Ajoute une entrée au journal avec un message et une heure.
     * @param message Le message à ajouter.
     * @param heure L'heure de l'entrée (par défaut, l'heure actuelle).
     */
    void ajouterEntree(const QString& message,
                       const QDateTime& heure = QDateTime::currentDateTime());

    /**
     * @brief Vide le journal.
     */
    void vider();

    /**
     * @brief Retourne la liste des entrées du journal.
     * @return La liste des entrées du journal.
     * @note on  utilise  des references  afin  de ne pas  dupliquer
     * de tres gros  objets  comme le journal  qui  peut  rapidement devenir
     * volumineux ,  et  const permet  ici  de bloquer l'accès  à l'écriture  des
     *  objets référencés
     */
    const QList<EntreeJournal>& getEntrees() const;

    /**
     * @brief Retourne le texte complet du journal.
     * @return Le texte complet du journal.
     */
    QString texteComplet() const;

    /**
     * @brief Vérifie si le journal est vide.
     * @return true si le journal est vide, false sinon.
     */
    bool estVide() const;

private:
    QList<EntreeJournal> listEntrees;
};

#endif // JOURNAL_H
