#ifndef SERIALISEURJSON_H
#define SERIALISEURJSON_H

/**
 * @file serialiseurjson.h
 * @brief Sérialiseur concret d'import/export du modèle au format JSON.
 * @author BARRO Lamine
 */

#include "iserialiseur.h"
#include <QHash>
#include <QJsonObject>
#include <memory>

class AbstractTache;

/**
 * @class SerialiseurJson
 * @brief Sauvegarde et recharge un ModeleElements (tâches, chaînes, workflows,
 *        planifications, ressources, paramètres, journaux et dépendances) en JSON.
 *
 * Génère un document JSON indenté comportant les métadonnées de format ("JobScheduler", version 1)
 * et assure un chargement atomique en validant toute l'arborescence en mémoire avant de modifier le modèle.
 */
class SerialiseurJson : public ISerialiseur {
public:
    /**
     * @brief Constructeur par défaut.
     */
    SerialiseurJson() = default;

    /**
     * @brief Destructeur virtuel par défaut.
     */
    ~SerialiseurJson() override = default;

    /**
     * @brief Sérialise les éléments racines du modèle et écrit le document JSON indenté dans le fichier.
     * @param modele Modèle à exporter.
     * @param chemin Chemin du fichier JSON de destination.
     * @return true si l'ouverture et l'écriture intégrale ont réussi, false si le chemin est vide ou en cas d'erreur d'E/S.
     */
    bool sauvegarder(const ModeleElements& modele, const QString& chemin) const override;

    /**
     * @brief Lit un fichier JSON, reconstruit toute l'arborescence en mémoire puis remplace le contenu du modèle.
     *
     * Si le JSON est invalide ou incomplet, le modèle passé en paramètre reste inchangé.
     * @param modele Modèle cible à remplacer.
     * @param chemin Chemin du fichier JSON à charger.
     * @return true si le fichier est valide et a été chargé dans le modèle, false sinon.
     */
    bool charger(ModeleElements& modele, const QString& chemin) const override;

    /**
     * @brief Retourne l'extension par défaut pour le format JSON.
     * @return La chaîne "json".
     */
    QString extensionParDefaut() const override;

private:
    /**
     * @brief Convertit récursivement un élément du modèle (Tache, ChaineTaches ou Workflow) en QJsonObject.
     *
     * Inclut les attributs communs (id, titre, description, échéance ISO, état, planification),
     * les données spécifiques d'une tâche (commande, durées, code retour, ressources, journal, paramètres),
     * ainsi que les enfants et les dépendances (par identifiants sourceId/destinationId) pour les composites.
     * @param element Pointeur vers l'élément à sérialiser.
     * @return Objet JSON représentant l'élément (objet vide si element est nullptr).
     */
    QJsonObject serialiserElement(const AbstractTache* element) const;

    /**
     * @brief Reconstruit récursivement un élément métier à partir de sa représentation JSON.
     *
     * Pour un Workflow, reconstruit d'abord tous les enfants afin de renseigner indexParId,
     * puis recrée les dépendances en résolvant sourceId et destinationId (avec rejet des cycles).
     * Restaure ensuite l'état et la planification puis enregistre l'élément dans indexParId.
     * @param obj Objet JSON décrivant l'élément.
     * @param indexParId Table de correspondance UUID -> AbstractTache* alimentée au fil du parcours.
     * @return Pointeur unique vers l'élément reconstruit, ou nullptr si le type ou un enfant est invalide.
     */
    std::unique_ptr<AbstractTache> deserialiserElement(
        const QJsonObject& obj,
        QHash<QString, AbstractTache*>& indexParId) const;
};

#endif // SERIALISEURJSON_H