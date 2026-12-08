#ifndef RESSOURCES_H
#define RESSOURCES_H

/**
 * @file Ressources.h
 * @brief Ressources matérielles et limite temporelle associées à une tâche.
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include "Types.h"

/**
 * @class Ressources
 * @brief Décrit les ressources allouées à l'exécution d'une tâche simple.
 */
class Ressources {
public:
    Ressources(int nombreMachines = 1,
               int nombreCoeurs = 1,
               Duration tempsMaximal = Duration{3600});

    int nombreMachines() const;
    void setNombreMachines(int nombreMachines);

    int nombreCoeurs() const;
    void setNombreCoeurs(int nombreCoeurs);

    Duration tempsMaximal() const;
    void setTempsMaximal(Duration tempsMaximal);

private:
    int m_nombreMachines;
    int m_nombreCoeurs;
    Duration m_tempsMaximal;
};

#endif // RESSOURCES_H
