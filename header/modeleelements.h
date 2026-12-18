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
 * @brief Implémentation de QAbstractItemModel gérant l'arborescence des tâches, chaînes et workflows.
 *
 * Assure la propriété exclusive des éléments racines via std::unique_ptr, expose les données
 * et l'édition en place aux vues Qt, détecte les cycles de dépendances et délègue la persistance
 * aux classes implémentant ISerialiseur.
 */
class ModeleElements : public QAbstractItemModel {
    Q_OBJECT

public:
    /**
     * @enum Colonnes
     * @brief Indices des colonnes exposées par le modèle dans les vues tabulaires ou arborescentes.
     */
    enum Colonnes {
        ColTitre = 0,   /**< Titre de l'élément (éditable). */
        ColType,        /**< Type textuel : "Tâche", "Chaîne" ou "Workflow". */
        ColEtat,        /**< État d'exécution courant (éditable). */
        ColProgression, /**< Pourcentage d'avancement calculé. */
        ColEcheance,    /**< Date et heure d'échéance (éditable). */
        NbColonnes      /**< Nombre total de colonnes du modèle. */
    };

    /**
     * @enum RolesPersonnalises
     * @brief Rôles Qt personnalisés utilisés par les proxies de filtrage et les vues.
     */
    enum RolesPersonnalises {
        RolePointeurElement = Qt::UserRole + 1, /**< Pointeur brut (void*) vers l'AbstractTache associée. */
        RoleIdElement,                          /**< Identifiant unique de l'élément. */
        RoleEtatBrut,                           /**< Valeur brute de type Etat (encapsulée dans un QVariant). */
        RoleProgressionBrute,                   /**< Progression numérique brute. */
        RoleEstEnRetard                         /**< Booléen indiquant si l'élément est en retard. */
    };

    /**
     * @brief Construit un modèle vide.
     * @param parent Objet QObject parent.
     */
    explicit ModeleElements(QObject* parent = nullptr);

    /**
     * @brief Destructeur virtuel par défaut (libère en cascade toutes les racines et leurs sous-éléments).
     */
    ~ModeleElements() override = default;

    // Interface QAbstractItemModel

    /**
     * @brief Construit un QModelIndex pour l'enfant situé à la position (row, column) sous parent.
     * @param row Indice de ligne.
     * @param column Indice de colonne.
     * @param parent Index du conteneur parent (invalide pour les éléments racines).
     * @return QModelIndex valide embarquant le pointeur vers l'AbstractTache, ou index invalide hors bornes.
     */
    QModelIndex index(int row, int column, const QModelIndex& parent = QModelIndex()) const override;

    /**
     * @brief Retourne l'index du conteneur parent d'un élément donné (toujours en colonne 0).
     * @param child Index de l'élément enfant.
     * @return QModelIndex du parent, ou index invalide si l'élément est une racine.
     */
    QModelIndex parent(const QModelIndex& child) const override;

    /**
     * @brief Retourne le nombre d'enfants directs d'un index donné.
     * @param parent Index parent (invalide pour compter les racines).
     * @return Nombre d'enfants directs (0 si parent est en colonne > 0 ou désigne une Tache feuille).
     */
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;

    /**
     * @brief Retourne le nombre fixe de colonnes du modèle (NbColonnes).
     * @param parent Index parent (inutilisé).
     * @return Nombre de colonnes (5).
     */
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;

    /**
     * @brief Fournit les données d'une cellule pour l'affichage ou les rôles personnalisés.
     * @param index Index de la cellule interrogée.
     * @param role Rôle Qt demandé (Qt::DisplayRole, RoleEtatBrut, RoleEstEnRetard, RolePointeurElement).
     * @return Donnée encapsulée dans un QVariant, ou QVariant invalide si non géré.
     */
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    /**
     * @brief Modifie en place le titre, l'état ou l'échéance d'un élément lors d'une édition (Qt::EditRole).
     *
     * Refuse un titre vide ou déjà utilisé (en émettant titreRefuse()), valide la date d'échéance,
     * propage la notification aux parents composites en cas de changement d'état et émet modeleModifie().
     * @param index Index de la cellule modifiée.
     * @param value Nouvelle valeur saisie.
     * @param role Rôle d'édition (seul Qt::EditRole est traité).
     * @return true si la modification a été appliquée, false sinon.
     */
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

    /**
     * @brief Indique les capacités d'interaction d'une cellule.
     * @param index Index de la cellule.
     * @return Drapeaux Qt de base complétés par Qt::ItemIsEditable pour ColTitre, ColEtat et ColEcheance.
     */
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    /**
     * @brief Fournit les titres et l'alignement des en-têtes horizontaux du modèle.
     * @param section Numéro de colonne.
     * @param orientation Orientation de l'en-tête (seule Qt::Horizontal est gérée).
     * @param role Rôle demandé (Qt::DisplayRole ou Qt::TextAlignmentRole).
     * @return Libellé traduit, alignement centré pour ColEtat/ColProgression, ou QVariant invalide.
     */
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    // Opérations métiers

    /**
     * @brief Insère un nouvel élément à la racine ou dans le conteneur composite désigné par parentIndex.
     *
     * Encadre l'insertion par beginInsertRows()/endInsertRows() sur la colonne 0 du parent,
     * notifie le composite parent et émet modeleModifie().
     * @param element Élément à insérer (propriété transférée au modèle).
     * @param parentIndex Index du conteneur parent, ou index invalide pour une insertion à la racine.
     * @return true si l'insertion a réussi, false si element est nul ou si le parent n'est pas un composite.
     */
    bool ajouterTache(std::unique_ptr<AbstractTache> element, const QModelIndex& parentIndex = QModelIndex());

    /**
     * @brief Supprime l'élément identifié par son UUID ainsi que tout son contenu éventuel.
     *
     * Encadre la destruction par beginRemoveRows()/endRemoveRows() et émet modeleModifie().
     * @param id Identifiant unique de l'élément à supprimer.
     * @return true si l'élément a été trouvé et supprimé, false sinon.
     */
    bool supprimerTache(const QString& id);

    /**
     * @brief Recherche tous les éléments de l'arbre dont le titre contient une sous-chaîne donnée.
     * @param titre Sous-chaîne recherchée (insensible à la casse).
     * @return Liste de pointeurs non-propriétaires vers les éléments correspondants.
     */
    QList<AbstractTache*> rechercher(const QString& titre) const;

    /**
     * @brief Vérifie récursivement si au moins un Workflow du modèle contient un cycle de dépendances.
     * @return true si un cycle est détecté, false sinon.
     */
    bool contientCycle() const;

    /**
     * @brief Sauvegarde le modèle dans un fichier en déléguant la mise en forme au sérialiseur fourni.
     * @param cheminFichier Chemin du fichier de destination.
     * @param serialiseur Implémentation concrète de ISerialiseur (JSON, XML, etc.).
     * @return true si la sauvegarde a réussi, false sinon.
     */
    bool enregistrer(const QString& cheminFichier, const ISerialiseur& serialiseur) const;

    /**
     * @brief Charge le modèle depuis un fichier de manière atomique avec détection de cycles.
     *
     * Charge d'abord les données dans un modèle temporaire ; en cas d'erreur de lecture ou de cycle
     * (émission de cycleDetecte()), le modèle courant reste intact. Sinon, remplace m_taches
     * entre beginResetModel()/endResetModel() et émet modeleModifie().
     * @param cheminFichier Chemin du fichier source.
     * @param serialiseur Implémentation concrète de ISerialiseur.
     * @return true si le chargement a réussi et est cohérent, false sinon.
     */
    bool charger(const QString& cheminFichier, const ISerialiseur& serialiseur);

    /**
     * @brief Supprime tous les éléments du modèle entre beginResetModel()/endResetModel() et émet modeleModifie().
     */
    void vider();

    // Accès utilitaires

    /**
     * @brief Extrait le pointeur AbstractTache* encapsulé dans un QModelIndex.
     * @param index Index issu de ce modèle.
     * @return Pointeur non-propriétaire vers l'élément, ou nullptr si l'index est invalide.
     */
    AbstractTache* elementDepuisIndex(const QModelIndex& index) const;

    /**
     * @brief Reconstruit le QModelIndex correspondant à un élément métier et une colonne donnés.
     * @param element Pointeur vers l'élément recherché.
     * @param colonne Numéro de colonne souhaité (0 par défaut).
     * @return QModelIndex valide, ou index invalide si l'élément est absent du modèle ou la colonne hors bornes.
     */
    QModelIndex indexDepuisElement(const AbstractTache* element, int colonne = 0) const;

    /**
     * @brief Recherche un élément dans toute l'arborescence à partir de son identifiant unique.
     * @param id Identifiant UUID recherché.
     * @return Pointeur vers l'élément trouvé, ou nullptr si introuvable ou si id est vide.
     */
    AbstractTache* trouverParId(const QString& id) const;

    /**
     * @brief Donne un accès en lecture seule au vecteur des éléments racines.
     * @return Référence constante sur m_taches.
     */
    const std::vector<std::unique_ptr<AbstractTache>>& racines() const;

    /**
     * @brief Vérifie si un titre exact (insensible à la casse) est déjà attribué dans le modèle.
     * @param titre Titre candidat à vérifier.
     * @param elementExclu Élément à ignorer lors de la comparaison (utile lors d'un renommage).
     * @return true si un autre élément possède déjà ce titre, false sinon.
     */
    bool titreExisteDeja(const QString& titre, const AbstractTache* elementExclu = nullptr) const;

    /**
     * @brief Notifie les vues qu'un élément a été modifié et propage le rafraîchissement à ses parents composites.
     *
     * Émet dataChanged() sur toute la ligne de l'élément, puis sur les colonnes ColEtat et ColProgression
     * de chacun de ses ancêtres jusqu'à la racine.
     * @param element Élément métier modifié.
     */
    void notifierModification(const AbstractTache* element);

signals:
    /**
     * @brief Signal émis après toute modification structurelle ou d'attribut via le modèle.
     */
    void modeleModifie();

    /**
     * @brief Signal émis lorsqu'un cycle de dépendances est détecté (ex. lors d'un chargement).
     * @param message Description explicative de l'erreur détectée.
     */
    void cycleDetecte(const QString& message);

    /**
     * @brief Signal émis lorsqu'une tentative de renommage en place est refusée pour cause de doublon.
     * @param message Message expliquant le refus.
     */
    void titreRefuse(const QString& message);

private:
    /**
     * @brief Parcours récursif en profondeur pour retrouver un élément par son identifiant.
     * @param courant Nœud actuellement visité.
     * @param id Identifiant recherché.
     * @return Pointeur vers l'élément trouvé, ou nullptr.
     */
    AbstractTache* trouverParIdRecursif(AbstractTache* courant, const QString& id) const;

    /**
     * @brief Parcours récursif collectant tous les éléments dont le titre contient la sous-chaîne donnée.
     * @param courant Nœud actuellement visité.
     * @param titre Sous-chaîne recherchée.
     * @param resultats Liste accumulant les pointeurs trouvés.
     */
    void rechercherRecursif(AbstractTache* courant, const QString& titre, QList<AbstractTache*>& resultats) const;

    /**
     * @brief Vérifie récursivement l'absence de cycle dans courant (si Workflow) et tous ses sous-éléments.
     * @param courant Nœud actuellement inspecté.
     * @return true si un cycle est détecté dans ce sous-arbre, false sinon.
     */
    bool contientCycleRecursif(const AbstractTache* courant) const;

    /**
     * @brief Recherche récursive d'un doublon de titre exact (insensible à la casse).
     * @param courant Nœud actuellement inspecté.
     * @param titreNettoye Titre candidat déjà nettoyé avec trimmed().
     * @param elementExclu Élément exclu de la comparaison.
     * @return true si un doublon existe dans ce sous-arbre, false sinon.
     */
    bool titreExisteDejaRecursif(const AbstractTache* courant, const QString& titreNettoye, const AbstractTache* elementExclu) const;

    /**
     * @brief Liste ordonnée des éléments racines détenus par le modèle.
     *
     * Contient uniquement le premier niveau de l'arbre ; les sous-éléments d'une TacheComposite
     * sont détenus exclusivement par leur conteneur parent.
     */
    std::vector<std::unique_ptr<AbstractTache>> m_taches;
};

#endif // MODELEELEMENTS_H