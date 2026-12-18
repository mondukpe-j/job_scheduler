#ifndef FILTRETACHESPROXYMODEL_H
#define FILTRETACHESPROXYMODEL_H

/**
 * @file filtretachesproxymodel.h
 * @brief Proxy de filtrage multi-critères pour ModeleElements.
 * @author BARRO Lamine
 */

#include "Types.h"
#include <QSet>
#include <QSortFilterProxyModel>
#include <QString>
#include <set>

/**
 * @class FiltreTachesProxyModel
 * @brief Modèle proxy filtrant récursivement les éléments de ModeleElements selon plusieurs critères.
 *
 * Intercalé entre ModeleElements et la vue arborescente (QTreeView), ce proxy permet de combiner
 * un filtre textuel sur le titre, un filtrage par type d'élément, un filtrage par état et un filtre
 * sur le dépassement d'échéance tout en conservant les conteneurs parents des éléments correspondants.
 */
class FiltreTachesProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    /**
     * @brief Construit le proxy et active le filtrage récursif ainsi que le tri/filtrage dynamique.
     * @param parent Objet QObject parent (gestion mémoire Qt).
     */
    explicit FiltreTachesProxyModel(QObject* parent = nullptr);

    /**
     * @brief Définit le texte de recherche appliqué sur le titre des éléments.
     *
     * La chaîne est nettoyée avec trimmed() et la comparaison est insensible à la casse.
     * Invalide le filtre si le critère a changé.
     * @param texte Motif de recherche (chaîne vide pour désactiver ce critère).
     */
    void setFiltreTitre(const QString& texte);

    /**
     * @brief Définit l'ensemble des types d'éléments autorisés ("Tâche", "Chaîne", "Workflow").
     * @param types Ensemble des types retenus (vide pour accepter tous les types).
     */
    void setTypesActifs(const QSet<QString>& types);

    /**
     * @brief Définit l'ensemble des états autorisés.
     * @param etats Ensemble des états retenus (vide pour accepter tous les états).
     */
    void setEtatsActifs(const std::set<Etat>& etats);

    /**
     * @brief Active ou désactive le filtrage sur les seuls éléments en retard.
     * @param uniquementEnRetard true pour ne conserver que les éléments en retard, false sinon.
     */
    void setUniquementEnRetard(bool uniquementEnRetard);

    /**
     * @brief Réinitialise tous les critères de filtrage (titre, types, états et retard) et rafraîchit la vue.
     */
    void reinitialiserFiltres();

    /**
     * @brief Compte le nombre de filtres actifs issus du menu de filtrage.
     * @return Somme du nombre de types cochés, d'états cochés, plus 1 si le filtre de retard est actif.
     */
    int nombreFiltresActifs() const;

protected:
    /**
     * @brief Détermine si une ligne du modèle source satisfait l'ensemble des critères de filtrage actifs.
     * @param sourceRow Indice de ligne dans le modèle source.
     * @param sourceParent Index parent dans le modèle source.
     * @return true si la ligne doit être affichée (ou si aucun modèle source n'est défini), false sinon.
     */
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    QString m_filtreTitre;             /**< Motif textuel recherché dans le titre (vide = aucun filtre). */
    QSet<QString> m_typesActifs;       /**< Types d'éléments autorisés (vide = tous les types). */
    std::set<Etat> m_etatsActifs;      /**< États autorisés (vide = tous les états). */
    bool m_uniquementEnRetard = false; /**< Si true, seuls les éléments en retard sont conservés. */
};

#endif // FILTRETACHESPROXYMODEL_H