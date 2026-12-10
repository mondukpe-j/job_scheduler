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

/**
 * @brief Convertit un état en chaîne de caractères.
 * @param etat L'état à convertir.
 * @return La représentation en chaîne de caractères de l'état.
 */
QString etatVersChaine(Etat etat);

/**
 * @brief Convertit une chaîne de caractères en état.
 * @param texte La chaîne de caractères à convertir.
 * @return L'état correspondant à la chaîne de caractères.
 */
Etat chaineVersEtat(const QString& texte);

/**
 * @brief Convertit un type de planification en chaîne de caractères.
 * @param type Le type de planification à convertir.
 * @return La représentation en chaîne de caractères du type de planification.
 */
QString typePlanificationVersChaine(TypePlanification type);

/**
 * @brief Convertit une chaîne de caractères en type de planification.
 * @param texte La chaîne de caractères à convertir.
 * @return Le type de planification correspondant à la chaîne de caractères.
 */
TypePlanification chaineVersTypePlanification(const QString& texte);

/**
 * @brief Convertit une condition de dépendance en chaîne de caractères.
 * @param condition La condition de dépendance à convertir.
 * @return La représentation en chaîne de caractères de la condition de dépendance.
 */
QString conditionVersChaine(ConditionDependance condition);

/**
 * @brief Convertit une chaîne de caractères en condition de dépendance.
 * @param texte La chaîne de caractères à convertir.
 * @return La condition de dépendance correspondant à la chaîne de caractères.
 */
ConditionDependance chaineVersCondition(const QString& texte);

#endif // TYPES_H
