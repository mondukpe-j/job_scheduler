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
                  Duration frequence = Duration{0}, int nbExecPrevues = 1);

    TypePlanification gettype() const;
    void setType(TypePlanification type);

    QDateTime getdateDebut() const;
    void setDateDebut(const QDateTime& dateDebut);

    Duration getfrequence() const;
    bool setFrequence(Duration frequence);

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

    int getNbExecPrevues() const;  // Méthode pour obtenir le nombre d'exécutions prévues
    int getNbExecutions() const;  // Méthode pour obtenir le nombre d'exécutions effectuées

    bool setNbExecPrevues(int nb);  // Méthode pour définir le nombre d'exécutions prévues

    void saveExecution();  // Méthode pour enregistrer une exécution

    void reinitExec();  // Méthode pour réinitialiser le compteur d'exécutions

    bool estTerminee() const;  // Méthode pour verifier si la planification est terminée (pour les planifications récurrentes)

private:
    TypePlanification type = TypePlanification::PONCTUELLE;
    QDateTime dateDebut = QDateTime::currentDateTime();
    Duration frequence = Duration{0};
    //attributs ajoutés pour la gestion des planifications récurrentes
    int nbExecPrevues = 1;  // Nombre d'exécutions prévues pour les planifications récurrentes
    int nbExecutions = 0;  // Nombre d'exécutions effectuées pour les planifications récurrentes
};

#endif // PLANIFICATION_H
