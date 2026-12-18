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
 * @brief Sauvegarde et recharge un ModeleElements dans un fichier XML (.task) sous la racine `<gestionnaire>`.
 *
 * Utilise QXmlStreamWriter et QXmlStreamReader avec une lecture en deux passes (reconstruction de
 * l'arborescence puis résolution différée des dépendances par identifiants) et un remplacement atomique du modèle.
 */
class SerialiseurXml : public ISerialiseur {
public:
    /**
     * @brief Constructeur par défaut.
     */
    SerialiseurXml() = default;

    /**
     * @brief Destructeur virtuel par défaut.
     */
    ~SerialiseurXml() override = default;

    /**
     * @brief Écrit le modèle au format XML indenté (4 espaces) dans le fichier indiqué.
     * @param modele Modèle à exporter.
     * @param chemin Chemin du fichier `.task` de destination.
     * @return true si l'écriture s'est terminée sans erreur de flux ni de fichier, false sinon.
     */
    bool sauvegarder(const ModeleElements& modele, const QString& chemin) const override;

    /**
     * @brief Charge un fichier XML `<gestionnaire>`, résout les dépendances puis remplace atomiquement le modèle.
     *
     * Effectue d'abord la lecture complète en mémoire (passe 1), rattache ensuite les dépendances en
     * attente à leurs Workflow respectifs via indexParId (passe 2), et ne modifie le modèle qu'en cas de succès.
     * @param modele Modèle cible à remplacer.
     * @param chemin Chemin du fichier XML à lire.
     * @return true si le document XML est valide et chargé, false sinon.
     */
    bool charger(ModeleElements& modele, const QString& chemin) const override;

    /**
     * @brief Retourne l'extension par défaut pour le format XML personnalisé.
     * @return La chaîne "task".
     */
    QString extensionParDefaut() const override;

private:
    /**
     * @struct DependanceEnAttente
     * @brief Enregistrement temporaire d'une dépendance en attente de résolution des pointeurs lors du chargement XML.
     *
     * Permet de différer l'appel à Workflow::ajouterDependance() tant que tous les nœuds
     * du fichier n'ont pas été instanciés et indexés par UUID.
     */
    struct DependanceEnAttente
    {
        Workflow* workflow = nullptr;                              /**< Workflow propriétaire dans lequel la dépendance sera ajoutée. */
        QString sourceId;                                          /**< Identifiant UUID de l'élément source attendu. */
        QString destinationId;                                     /**< Identifiant UUID de l'élément destination bloqué. */
        ConditionDependance condition = ConditionDependance::SUCCES; /**< Condition requise sur la source. */
    };

    /**
     * @brief Écrit récursivement un élément sous forme de balise `<tache>`, `<chaine>` ou `<workflow>`.
     *
     * Sérialise les attributs `id` et `titre`, les sous-balises métier (description, échéance, statut,
     * planification, ressources, paramètres, journal, enfants) ainsi que les balises `<dependance>`
     * entrantes lorsque l'élément appartient à un Workflow parent.
     * @param writer Flux d'écriture XML actif.
     * @param element Élément à écrire.
     * @param workflowParent Workflow parent direct (ou nullptr si racine ou enfant d'une chaîne).
     */
    void ecrireElement(QXmlStreamWriter& writer, const AbstractTache* element, const Workflow* workflowParent) const;

    /**
     * @brief Lit récursivement la balise courante (`<tache>`, `<chaine>` ou `<workflow>`) et construit l'objet métier.
     *
     * Enregistre chaque élément créé dans indexParId et empile les dépendances rencontrées (qu'elles soient
     * déclarées sur un élément enfant ou directement sous `<workflow>`) dans dependancesEnAttente.
     * @param reader Flux de lecture XML positionné sur la balise ouvrante de l'élément.
     * @param workflowParent Workflow parent direct (ou nullptr).
     * @param indexParId Table de correspondance UUID -> AbstractTache* complétée durant le parcours.
     * @param dependancesEnAttente Liste accumulant les dépendances à résoudre en passe 2.
     * @return Pointeur unique vers l'élément instancié, ou nullptr si la balise est inconnue ou un enfant invalide.
     */
    std::unique_ptr<AbstractTache> lireElement(QXmlStreamReader& reader, Workflow* workflowParent, QHash<QString, AbstractTache*>& indexParId, std::vector<DependanceEnAttente>& dependancesEnAttente) const;
};

#endif // SERIALISEURXML_H