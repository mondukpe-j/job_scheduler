#include "Types.h"


/**
 * @file Types.cpp
 * @brief Implémentation des types personnalisés.
 * @author ASSOGBA Jean-Marie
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

TypePlanification chaineVersTypePlanification(const QString& texte) {
    if (texte == "PONCTUELLE") {
        return TypePlanification::PONCTUELLE;
    } else if (texte == "RECURRENTE") {
        return TypePlanification::RECURRENTE;
    }
    return TypePlanification::PONCTUELLE;
}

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

