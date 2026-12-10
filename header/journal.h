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
    Journal() = default; // Constructeur par défaut qui initialise la liste d'entrées à vide

    //on  utilise  des references  afin  de ne pas  dupliquer  
    //de tres gros  objets  comme le journal  qui  peut  rapidement
    //devenir volumineux ,  et  const permet  ici  de bloquer
    //l'accès  à l'écriture  des objets référencés

    /*Description des méthodes dasn le fichier Journal.cpp*/
    
    void ajouterEntree(const QString& message,
                       const QDateTime& heure = QDateTime::currentDateTime());
    void vider();

    const QList<EntreeJournal>& getEntrees() const;
    QString texteComplet() const;
    bool estVide() const;

private:
    QList<EntreeJournal> listEntrees;
};

#endif // JOURNAL_H
