#include "planification.h"

/**
 * @file planification.cpp
 * @brief Implémentation de la planification des tâches.
 * @author ASSOGBA Jean-Marie
 */

 Planification::Planification(TypePlanification type, const QDateTime& dateDebut, Duration frequence, int nbExecPrevues) {
    
    this->type = type;
    this->dateDebut = dateDebut;
    setFrequence(frequence); // Utiliser la méthode setFrequence pour valider la fréquence
    setNbExecPrevues(nbExecPrevues); // Utiliser la méthode setNbExecPrevues pour valider le nombre d'exécutions prévues
    this->nbExecutions = 0; // Initialiser le compteur d'exécutions à 0
 }

TypePlanification Planification::gettype() const {
    return type;
}

void Planification::setType(TypePlanification type) {
    this->type = type;
}

QDateTime Planification::getdateDebut() const {
    return dateDebut;
}

void Planification::setDateDebut(const QDateTime& dateDebut) {
    this->dateDebut = dateDebut;
}

Duration Planification::getfrequence() const {
    return frequence;
}

bool Planification::setFrequence(Duration frequence) {
    if (frequence.count() < 0) {
        return false; // Fréquence invalide
    }
    this->frequence = frequence;
    return true; // fréquence valide
}


QDateTime Planification::prochaineExecution(const QDateTime& /*dateRef*/) const {
    // Même formule pour ponctuelle et récurrente : une ponctuelle n'a qu'une exécution (voir estTerminee)
    if (estTerminee()) {
        return QDateTime(); // Planification terminée ,  c'est  une  sorte  de null  pour  les  dates
    }
    return this->dateDebut.addSecs(this->frequence.count() * this->nbExecutions);
}

bool Planification::estDue(const QDateTime& dateRef) const {
    QDateTime prochaineDate = prochaineExecution(dateRef);
    return !prochaineDate.isNull() && prochaineDate <= dateRef; // on vérifie que la prochaine date n'est pas nulle et qu'elle est inférieure ou égale à la date de référence
}

int Planification::getNbExecPrevues() const {
    return nbExecPrevues;
}

int Planification::getNbExecutions() const {
    return nbExecutions;
}

bool Planification::setNbExecPrevues(int nb) {
    if (nb < 1) {
        return false; // Nombre d'exécutions prévues invalide
    }
    nbExecPrevues = nb;
    return true; // Nombre d'exécutions prévues valide
}

void Planification::saveExecution() {
    if (!estTerminee()) {
        nbExecutions++;
    }
}

void Planification::reinitExec() {
    nbExecutions = 0;
}

bool Planification::estTerminee() const {
    // Une planification ponctuelle ne s'exécute qu'une fois, quel que soit nbExecPrevues
    int total = (type == TypePlanification::PONCTUELLE) ? 1 : nbExecPrevues;
    return nbExecutions >= total;
}
