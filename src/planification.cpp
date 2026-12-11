#include "planification.h"

/**
 * @file Planification.cpp
 * @brief Implémentation de la planification des tâches.
 * @author ASSOGBA Jean-Marie
 */

/**
 * @brief Constructeur de la classe Planification.
 * @param type Le type de planification.
 * @param dateDebut La date de début de la planification.
 * @param frequence La fréquence de la planification.
 * @param nbExecPrevues Le nombre d'exécutions prévues.
 */
 
 Planification::Planification(TypePlanification type, const QDateTime& dateDebut, Duration frequence, int nbExecPrevues) {
    
    this->type = type;
    this->dateDebut = dateDebut;
    setFrequence(frequence); // Utiliser la méthode setFrequence pour valider la fréquence
    setNbExecPrevues(nbExecPrevues); // Utiliser la méthode setNbExecPrevues pour valider le nombre d'exécutions prévues
    this->nbExecutions = 0; // Initialiser le compteur d'exécutions à 0
 }

 /**
 * @brief Retourne le type de la planification.
 * @return Le type de la planification.
 */
TypePlanification Planification::gettype() const {
    return type;
}

/**
 * @brief Définit le type de la planification.
 * @param type Le type de la planification.
 */
void Planification::setType(TypePlanification type) {
    this->type = type;
}

/**
 * @brief Retourne la date de début de la planification.
 * @return La date de début de la planification.
 */
QDateTime Planification::getdateDebut() const {
    return dateDebut;
}

/**
 * @brief Définit la date de début de la planification.
 * @param dateDebut La date de début de la planification.
 */
void Planification::setDateDebut(const QDateTime& dateDebut) {
    this->dateDebut = dateDebut;
}

/**
 * @brief Retourne la fréquence de la planification.
 * @return La fréquence de la planification.
 */
Duration Planification::getfrequence() const {
    return frequence;
}

/**
 * @brief Définit la fréquence de la planification.
 * @param frequence La fréquence de la planification.
 * @return true si la fréquence est valide, false sinon.
 */
bool Planification::setFrequence(Duration frequence) {
    if (frequence.count() < 0) {
        return false; // Fréquence invalide
    }
    this->frequence = frequence;
    return true; // fréquence valide
}


/**
 * @brief Retourne la prochaine date d'exécution de la planification.
 * @param dateRef La date de référence.
 * @return La prochaine date d'exécution de la planification.
 */
QDateTime Planification::prochaineExecution(const QDateTime& /*dateRef*/) const {
    // Même formule pour ponctuelle et récurrente : une ponctuelle n'a qu'une exécution (voir estTerminee)
    if (estTerminee()) {
        return QDateTime(); // Planification terminée ,  c'est  une  sorte  de null  pour  les  dates
    }
    return this->dateDebut.addSecs(this->frequence.count() * this->nbExecutions);
}

/**
 * @brief Vérifie si la planification est due.
 * @param dateRef La date de référence.
 * @return true si la planification est due, false sinon.
 */
bool Planification::estDue(const QDateTime& dateRef) const {
    QDateTime prochaineDate = prochaineExecution(dateRef);
    return !prochaineDate.isNull() && prochaineDate <= dateRef; // on vérifie que la prochaine date n'est pas nulle et qu'elle est inférieure ou égale à la date de référence
}

/**
 * @brief Retourne le nombre d'exécutions prévues.
 * @return Le nombre d'exécutions prévues.
 */
int Planification::getNbExecPrevues() const {
    return nbExecPrevues;
}

/**
 * @brief Retourne le nombre d'exécutions effectuées.
 * @return Le nombre d'exécutions effectuées.
 */
int Planification::getNbExecutions() const {
    return nbExecutions;
}

/**
 * @brief Définit le nombre d'exécutions prévues.
 * @param nb Le nombre d'exécutions prévues.
 * @return true si le nombre d'exécutions prévues est valide, false sinon.
 */
bool Planification::setNbExecPrevues(int nb) {
    if (nb < 1) {
        return false; // Nombre d'exécutions prévues invalide
    }
    nbExecPrevues = nb;
    return true; // Nombre d'exécutions prévues valide
}

/**
 * @brief Enregistre une exécution de la planification.
 */
void Planification::saveExecution() {
    if (!estTerminee()) {
        nbExecutions++;
    }
}

/**
 * @brief Réinitialise le nombre d'exécutions.
 */
void Planification::reinitExec() {
    nbExecutions = 0;
}

/**
 * @brief Vérifie si la planification est terminée.
 * @return true si la planification est terminée, false sinon.
 */
bool Planification::estTerminee() const {
    // Une planification ponctuelle ne s'exécute qu'une fois, quel que soit nbExecPrevues
    int total = (type == TypePlanification::PONCTUELLE) ? 1 : nbExecPrevues;
    return nbExecutions >= total;
}
