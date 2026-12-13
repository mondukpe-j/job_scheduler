#ifndef SERIALISEURJSON_H
#define SERIALISEURJSON_H

/**
 * @file serialiseurjson.h
 * @brief Sérialiseur concret d'import/export du modèle au format JSON.
 * @author ASSOGBA Jean-Marie, BARRO Lamine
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
 */
class SerialiseurJson : public ISerialiseur {
public:
    SerialiseurJson() = default;
    ~SerialiseurJson() override = default;

    bool sauvegarder(const ModeleElements& modele, const QString& chemin) const override;
    bool charger(ModeleElements& modele, const QString& chemin) const override;
    QString extensionParDefaut() const override;

private:
    QJsonObject serialiserElement(const AbstractTache* element) const;
    std::unique_ptr<AbstractTache> deserialiserElement(
        const QJsonObject& obj,
        QHash<QString, AbstractTache*>& indexParId) const;
};

#endif // SERIALISEURJSON_H