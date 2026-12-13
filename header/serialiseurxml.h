#ifndef SERIALISEURXML_H
#define SERIALISEURXML_H

/**
 * @file serialiseurxml.h
 * @brief Sérialiseur concret d'import/export du modèle au format XML (.task).
 * @author BARRO Lamine
 */

#include "iserialiseur.h"
#include "Types.h"
#include <QHash>
#include <QString>
#include <memory>
#include <vector>

class AbstractTache;
class QXmlStreamReader;
class QXmlStreamWriter;
class Workflow;

/**
 * @class SerialiseurXml
 * @brief Sauvegarde et recharge un ModeleElements dans un fichier XML (.task).
 */
class SerialiseurXml : public ISerialiseur {
public:
    SerialiseurXml() = default;
    ~SerialiseurXml() override = default;

    bool sauvegarder(const ModeleElements& modele, const QString& chemin) const override;
    bool charger(ModeleElements& modele, const QString& chemin) const override;
    QString extensionParDefaut() const override;

private:
    struct DependanceEnAttente
    {
        Workflow* workflow = nullptr;
        QString sourceId;
        QString destinationId;
        ConditionDependance condition = ConditionDependance::SUCCES;
    };

    void ecrireElement(QXmlStreamWriter& writer, const AbstractTache* element, const Workflow* workflowParent) const;

    std::unique_ptr<AbstractTache> lireElement(QXmlStreamReader& reader, Workflow* workflowParent, QHash<QString, AbstractTache*>& indexParId, std::vector<DependanceEnAttente>& dependancesEnAttente) const;
};

#endif // SERIALISEURXML_H
