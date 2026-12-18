#ifndef MODELEELEMENTS_H
#define MODELEELEMENTS_H

/**
 * @file modeleelements.h
 * @brief Modèle Qt hiérarchique exposant les éléments aux vues (QTreeView).
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include "abstracttache.h"
#include "iserialiseur.h"
#include <QAbstractItemModel>
#include <QList>
#include <memory>
#include <vector>

class ISerialiseur;

/**
 * @class ModeleElements
 * @brief Implémentation de QAbstractItemModel gérant l'arbre des tâches, chaînes et workflows.
 */
class ModeleElements : public QAbstractItemModel {
    Q_OBJECT

public:
    enum Colonnes {
        ColTitre = 0,
        ColType,
        ColEtat,
        ColProgression,
        ColEcheance,
        NbColonnes
    };

    enum RolesPersonnalises {
        RolePointeurElement = Qt::UserRole + 1,
        RoleIdElement,
        RoleEtatBrut,
        RoleProgressionBrute,
        RoleEstEnRetard
    };

    explicit ModeleElements(QObject* parent = nullptr);
    ~ModeleElements() override = default;

    // Interface QAbstractItemModel
    QModelIndex index(int row, int column, const QModelIndex& parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex& child) const override;
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    // Opérations métiers
    bool ajouterTache(std::unique_ptr<AbstractTache> element, const QModelIndex& parentIndex = QModelIndex());
    bool supprimerTache(const QString& id);
    QList<AbstractTache*> rechercher(const QString& titre) const;
    bool contientCycle() const;

    bool enregistrer(const QString& cheminFichier, const ISerialiseur& serialiseur) const;
    bool charger(const QString& cheminFichier, const ISerialiseur& serialiseur);
    void vider();

    // Accès utilitaires
    AbstractTache* elementDepuisIndex(const QModelIndex& index) const;
    QModelIndex indexDepuisElement(const AbstractTache* element, int colonne = 0) const;
    AbstractTache* trouverParId(const QString& id) const;
    const std::vector<std::unique_ptr<AbstractTache>>& racines() const;
    bool titreExisteDeja(const QString& titre, const AbstractTache* elementExclu = nullptr) const;

    void notifierModification(const AbstractTache* element);

signals:
    void modeleModifie();
    void cycleDetecte(const QString& message);
    void titreRefuse(const QString& message);

private:
    AbstractTache* trouverParIdRecursif(AbstractTache* courant, const QString& id) const;
    void rechercherRecursif(AbstractTache* courant, const QString& titre, QList<AbstractTache*>& resultats) const;
    bool contientCycleRecursif(const AbstractTache* courant) const;
    bool titreExisteDejaRecursif(const AbstractTache* courant, const QString& titreNettoye, const AbstractTache* elementExclu) const;

    /* m_taches contient uniquement les taches racines.
     * Les tâches contenues par une tâche composites sont uniquement détenues par celle dernière.*/
    std::vector<std::unique_ptr<AbstractTache>> m_taches;
};
#endif // MODELEELEMENTS_H
