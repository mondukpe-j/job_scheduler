#ifndef RESSOURCES_H
#define RESSOURCES_H

/**
 * @file ressources.h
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
    /**
     * @brief Construit les ressources d'une tâche.
     * @param nombreMachines Nombre de machines (au moins 1).
     * @param nombreCoeurs Nombre de cœurs (au moins 1).
     * @param tempsMaximal Temps d'exécution maximal (strictement positif).
     * @note Les valeurs passent par les setters : une valeur invalide est ignorée et la valeur par défaut est conservée.
     */
    Ressources(int nombreMachines = 1,
               int nombreCoeurs = 1,
               Duration tempsMaximal = Duration{1200}); // 20 minutes par défaut
    /*les retours  des setters  ont  ete  changés de void à  bool
    afin  de savoir  si l'opération a réussi , sachant  
    qu'on  fai t ujn  test sur la validité des arguments*/

    // Getters et Setters nombre de machines, nombre de coeurs et temps maximal

    /**
     * @brief Obtient le nombre de machines allouées.
     * @return Le nombre de machines.
     */
    int getNombreMachines() const;

    /**
     * @brief Définit le nombre de machines allouées.
     * @param nombreMachines Le nombre de machines.
     * @return true si la valeur est valide, false sinon.
     */
    bool setNombreMachines(int nombreMachines);
    

    /**
     * @brief Obtient le nombre de cœurs alloués.
     * @return Le nombre de cœurs.
     */
    int getNombreCoeurs() const;

    /**
     * @brief Définit le nombre de cœurs alloués.
     * @param nombreCoeurs Le nombre de cœurs.
     * @return true si la valeur est valide, false sinon.
     */
    bool setNombreCoeurs(int nombreCoeurs);

    /**
     * @brief Obtient le temps maximal alloué.
     * @return Le temps maximal en secondes.
     */
    Duration getTempsMaximal() const;

    /**
     * @brief Définit le temps maximal alloué.
     * @param tempsMaximal Le temps maximal en secondes.
     * @return true si la valeur est valide, false sinon.
     */
    bool setTempsMaximal(Duration tempsMaximal);

private:
    int nombreMachines = 1;
    int nombreCoeurs = 1;
    Duration tempsMaximal = Duration{1200}; // 20 minutes par défaut
};

#endif // RESSOURCES_H
