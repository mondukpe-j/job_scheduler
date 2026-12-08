#ifndef PLANIFICATION_H
#define PLANIFICATION_H

/**
 * @file Planification.h
 * @brief Gestion de la date de début et de la récurrence d'un élément.
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include "Types.h"
#include <QDateTime>

/**
 * @class Planification
 * @brief Définit quand et à quelle fréquence un élément doit être déclenché.
 */
class Planification {
public:
    Planification(TypePlanification type = TypePlanification::PONCTUELLE,
                  const QDateTime& dateDebut = QDateTime::currentDateTime(),
                  Duration frequence = Duration{0});

    TypePlanification type() const;
    void setType(TypePlanification type);

    QDateTime dateDebut() const;
    void setDateDebut(const QDateTime& dateDebut);

    Duration frequence() const;
    void setFrequence(Duration frequence);

    /**
     * @brief Calcule la prochaine date d'exécution à partir d'une date de référence.
     * @param dateRef Date courante ou temps simulé.
     * @return Prochaine date d'exécution valide, ou QDateTime invalide si terminée.
     */
    QDateTime prochaineExecution(const QDateTime& dateRef = QDateTime::currentDateTime()) const;

    /**
     * @brief Indique si l'élément doit démarrer à la date fournie.
     */
    bool estDue(const QDateTime& dateRef = QDateTime::currentDateTime()) const;

private:
    TypePlanification m_type;
    QDateTime m_dateDebut;
    Duration m_frequence;
};

#endif // PLANIFICATION_H
