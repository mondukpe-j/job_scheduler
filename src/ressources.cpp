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

int Ressources::getNombreMachines() const {
    return nombreMachines;
}

bool Ressources::setNombreMachines(int nbMachines) {
    if (nbMachines > 0) {
        nombreMachines = nbMachines;
        return true;
    }
    return false;
}

//nombre de coeurs ensuite

int Ressources::getNombreCoeurs() const {
    return nombreCoeurs;
}

bool Ressources::setNombreCoeurs(int nbCoeurs) {
    if (nbCoeurs > 0) {
        nombreCoeurs = nbCoeurs;
        return true;
    }
    return false;
}

//temps maximal enfin

Duration Ressources::getTempsMaximal() const {
    return tempsMaximal;
}

bool Ressources::setTempsMaximal(Duration tMaximal) {
    if (tMaximal.count() > 0) {
        tempsMaximal = tMaximal;
        return true;
    }
    return false;
}