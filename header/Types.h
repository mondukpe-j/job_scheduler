#ifndef TYPES_H
#define TYPES_H

/**
 * @file Types.h
 * @brief Déclaration des énumérations et types communs du modèle.
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include <chrono>
#include <QMetaType>
#include <QString>

/** @brief Type représentant une durée en secondes. */
using Duration = std::chrono::seconds;

/**
 * @enum Etat
 * @brief États possibles d'un élément du gestionnaire de tâches.
 */
enum class Etat {
    IGNOREE,
    EN_ATTENTE,
    EN_COURS,
    REUSSIE,
    ANNULEE,
    ECHOUEE
};

/**
 * @enum TypePlanification
 * @brief Mode de déclenchement d'une planification.
 */
enum class TypePlanification {
    PONCTUELLE,
    RECURRENTE
};

/**
 * @enum ConditionDependance
 * @brief Condition requise sur la tâche source pour débloquer la destination.
 */
enum class ConditionDependance {
    SUCCES,
    ECHEC,
    TERMINEE
};

Q_DECLARE_METATYPE(Etat)
Q_DECLARE_METATYPE(TypePlanification)
Q_DECLARE_METATYPE(ConditionDependance)

QString etatVersChaine(Etat etat);
Etat chaineVersEtat(const QString& texte);

QString typePlanificationVersChaine(TypePlanification type);
TypePlanification chaineVersTypePlanification(const QString& texte);

QString conditionVersChaine(ConditionDependance condition);
ConditionDependance chaineVersCondition(const QString& texte);

#endif // TYPES_H
