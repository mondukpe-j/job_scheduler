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
    /**
     * @brief Constructeur de la classe Planification.
     * @param type Le type de planification.
     * @param dateDebut La date de début de la planification.
     * @param frequence La fréquence de la planification.
     * @param nbExecPrevues Le nombre d'exécutions prévues.
     */
    Planification(TypePlanification type = TypePlanification::PONCTUELLE,
                  const QDateTime& dateDebut = QDateTime::currentDateTime(),
                  Duration frequence = Duration{0}, int nbExecPrevues = 1);

    /**
     * @brief Retourne le type de la planification.
     * @return Le type de la planification.
     */
    TypePlanification gettype() const;

    /**
     * @brief Définit le type de la planification.
     * @param type Le type de la planification.
     */
    void setType(TypePlanification type);

    /**
     * @brief Retourne la date de début de la planification.
     * @return La date de début de la planification.
     */
    QDateTime getdateDebut() const;

    /**
     * @brief Définit la date de début de la planification.
     * @param dateDebut La date de début de la planification.
     */
    void setDateDebut(const QDateTime& dateDebut);

    /**
     * @brief Retourne la fréquence de la planification.
     * @return La fréquence de la planification.
     */
    Duration getfrequence() const;

    /**
     * @brief Définit la fréquence de la planification.
     * @param frequence La fréquence de la planification.
     * @return true si la fréquence est valide, false sinon.
     */
    bool setFrequence(Duration frequence);

    /**
     * @brief Calcule la prochaine date d'exécution à partir d'une date de référence.
     * @param dateRef Date courante ou temps simulé.
     * @return Prochaine date d'exécution valide, ou QDateTime invalide si terminée.
     */
    QDateTime prochaineExecution(const QDateTime& dateRef = QDateTime::currentDateTime()) const;

    /**
     * @brief Vérifie si la planification est due.
     * @param dateRef La date de référence.
     * @return true si la planification est due, false sinon.
     */
    bool estDue(const QDateTime& dateRef = QDateTime::currentDateTime()) const;

    /**
     * @brief Retourne le nombre d'exécutions prévues.
     * @return Le nombre d'exécutions prévues.
     */
    int getNbExecPrevues() const;

    /**
     * @brief Retourne le nombre d'exécutions effectuées.
     * @return Le nombre d'exécutions effectuées.
     */
    int getNbExecutions() const;

    /**
     * @brief Définit le nombre d'exécutions prévues.
     * @param nb Le nombre d'exécutions prévues.
     * @return true si le nombre d'exécutions prévues est valide, false sinon.
     */
    bool setNbExecPrevues(int nb);

    /**
     * @brief Enregistre une exécution de la planification.
     */
    void saveExecution();

    /**
     * @brief Réinitialise le nombre d'exécutions.
     */
    void reinitExec();

    /**
     * @brief Vérifie si la planification est terminée.
     * @return true si la planification est terminée, false sinon.
     */
    bool estTerminee() const;

private:
    TypePlanification type = TypePlanification::PONCTUELLE;
    QDateTime dateDebut = QDateTime::currentDateTime();
    Duration frequence = Duration{0};
    //attributs ajoutés pour la gestion des planifications récurrentes
    int nbExecPrevues = 1;  // Nombre d'exécutions prévues pour les planifications récurrentes
    int nbExecutions = 0;  // Nombre d'exécutions effectuées pour les planifications récurrentes
};

#endif // PLANIFICATION_H
