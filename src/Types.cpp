#include "Types.h"


/**
 * @file Types.cpp
 * @brief Implémentation des types personnalisés.
 * @author ASSOGBA Jean-Marie
 */

/**
 * @brief Convertit un état en chaîne de caractères.
 * @param etat L'état à convertir.
 * @return La représentation en chaîne de caractères de l'état.
 */

 QString etatVersChaine(Etat etat) {
    /*un etat  peut  etre  IGNOREE,
    EN_ATTENTE,EN_COURS,REUSSIE,ANNULEE,ECHOUEE*/
    switch (etat) {
        case Etat::IGNOREE:
            return "IGNOREE";
        case Etat::EN_ATTENTE:
            return "EN_ATTENTE";
        case Etat::EN_COURS:
            return "EN_COURS";
        case Etat::REUSSIE:
            return "REUSSIE";
        case Etat::ANNULEE:
            return "ANNULEE";
        case Etat::ECHOUEE:
            return "ECHOUEE";
        default:
            return "IGNOREE";
    }
}

/**
 * @brief Convertit une chaîne de caractères en état.
 * @param texte La chaîne de caractères à convertir.
 * @return L'état correspondant à la chaîne de caractères.
 */


Etat chaineVersEtat(const QString& texte) {
    if (texte == "IGNOREE") {
        return Etat::IGNOREE;
    } else if (texte == "EN_ATTENTE") {
        return Etat::EN_ATTENTE;
    } else if (texte == "EN_COURS") {
        return Etat::EN_COURS;
    } else if (texte == "REUSSIE") {
        return Etat::REUSSIE;
    } else if (texte == "ANNULEE") {
        return Etat::ANNULEE;
    } else if (texte == "ECHOUEE") {
        return Etat::ECHOUEE;
    }
    return Etat::IGNOREE;
}

/**
 * @brief Convertit une chaîne de caractères en état.
 * @param texte La chaîne de caractères à convertir.
 * @return L'état correspondant à la chaîne de caractères.
 */

QString typePlanificationVersChaine(TypePlanification type){
    /*un type de planifaication  peut  etre  
    PONCTUELLE,RECURRENTE*/
    switch (type) {
        case TypePlanification::PONCTUELLE:
            return "PONCTUELLE";
        case TypePlanification::RECURRENTE:
            return "RECURRENTE";
        default:
            return "PONCTUELLE";
    }
}

/**
 * @brief Convertit une chaîne de caractères en type de planification.
 * @param texte La chaîne de caractères à convertir.
 * @return Le type de planification correspondant à la chaîne de caractères.
 */
TypePlanification chaineVersTypePlanification(const QString& texte) {
    if (texte == "PONCTUELLE") {
        return TypePlanification::PONCTUELLE;
    } else if (texte == "RECURRENTE") {
        return TypePlanification::RECURRENTE;
    }
    return TypePlanification::PONCTUELLE;
}

/**
 * @brief Convertit une condition de dépendance en chaîne de caractères.
 * @param condition La condition de dépendance à convertir.
 * @return La représentation en chaîne de caractères de la condition de dépendance.
 */

QString conditionVersChaine(ConditionDependance condition){
    /*une condition  peut  etre  SUCCES,ECHEC,TERMINEE*/
    switch (condition) {
        case ConditionDependance::SUCCES:
            return "SUCCES";
        case ConditionDependance::ECHEC:
            return "ECHEC";
        case ConditionDependance::TERMINEE:
            return "TERMINEE";
        default:
            return "SUCCES";
    }
}

/**
 * @brief Convertit une chaîne de caractères en condition de dépendance.
 * @param texte La chaîne de caractères à convertir.
 * @return La condition de dépendance correspondant à la chaîne de caractères.
 */

ConditionDependance chaineVersCondition(const QString& texte){
    
    if (texte == "SUCCES") {
        return ConditionDependance::SUCCES;
    } else if (texte == "ECHEC") {
        return ConditionDependance::ECHEC;
    } else if (texte == "TERMINEE") {
        return ConditionDependance::TERMINEE;
    }
    return ConditionDependance::SUCCES;
}

