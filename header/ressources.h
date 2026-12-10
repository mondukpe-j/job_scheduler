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
               Duration tempsMaximal = Duration{1200}); // 20 minutes par défaut
    /*les retours  des setters  ont  ete  changés de void à  bool
    afin  de savoir  si l'opération a réussi , sachant  
    qu'on  fai t ujn  test sur la validité des arguments*/

    // Getters et Setters nombre de machines, nombre de coeurs et temps maximal
    int getNombreMachines() const;
    bool setNombreMachines(int nombreMachines);
    

    int getNombreCoeurs() const;
    bool setNombreCoeurs(int nombreCoeurs);

    Duration getTempsMaximal() const;
    bool setTempsMaximal(Duration tempsMaximal);

private:
    int nombreMachines = 1;
    int nombreCoeurs = 1;
    Duration tempsMaximal = Duration{1200}; // 20 minutes par défaut
};

#endif // RESSOURCES_H
