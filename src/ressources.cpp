#include "ressources.h"

/**
 * @file Ressources.cpp
 * @brief Implémentation de la classe Ressources.
 * @author ASSOGBA Jean-Marie
 */

Ressources::Ressources(int nbMachines, int nbCoeurs, Duration tMaximal){
    setNombreMachines(nbMachines);
    setNombreCoeurs(nbCoeurs);
    setTempsMaximal(tMaximal);
}

//nombre machine d'abord

/**
 * @brief Obtient le nombre de machines allouées.
 * @return Le nombre de machines.
 */
int Ressources::getNombreMachines() const {
    return nombreMachines;
}

/**
 * @brief Définit le nombre de machines allouées.
 * @param nbMachines Le nombre de machines.
 * @return true si la valeur est valide, false sinon.
 */
bool Ressources::setNombreMachines(int nbMachines) {
    if (nbMachines > 0) {
        nombreMachines = nbMachines;
        return true;
    }
    return false;
}

//nombre de coeurs ensuite

/**
 * @brief Obtient le nombre de cœurs alloués.
 * @return Le nombre de cœurs.
 */
int Ressources::getNombreCoeurs() const {
    return nombreCoeurs;
}

/**
 * @brief Définit le nombre de cœurs alloués.
 * @param nbCoeurs Le nombre de cœurs.
 * @return true si la valeur est valide, false sinon.
 */
bool Ressources::setNombreCoeurs(int nbCoeurs) {
    if (nbCoeurs > 0) {
        nombreCoeurs = nbCoeurs;
        return true;
    }
    return false;
}

//temps maximal enfin

/**
 * @brief Obtient le temps maximal alloué.
 * @return Le temps maximal en secondes.
 */
Duration Ressources::getTempsMaximal() const {
    return tempsMaximal;
}

/**
 * @brief Définit le temps maximal alloué.
 * @param tMaximal Le temps maximal en secondes.
 * @return true si la valeur est valide, false sinon.
 */
bool Ressources::setTempsMaximal(Duration tMaximal) {
    if (tMaximal.count() > 0) {
        tempsMaximal = tMaximal;
        return true;
    }
    return false;
}