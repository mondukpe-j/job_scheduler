/**
 * @file filtretachesproxymodel.cpp
 * @brief Implémentation du filtre FiltreTachesProxyModel.
 * @author BARRO Lamine
 */

#include "filtretachesproxymodel.h"
#include "modeleelements.h"

FiltreTachesProxyModel::FiltreTachesProxyModel(QObject* parent) : QSortFilterProxyModel(parent) {
    setRecursiveFilteringEnabled(true); // Garde les parents visibles si un enfant correspond
    setDynamicSortFilter(true);
}

void FiltreTachesProxyModel::setFiltreTitre(const QString& texte) {
    const QString nettoye = texte.trimmed();
    if (m_filtreTitre == nettoye)
        return;

    m_filtreTitre = nettoye;
    invalidateFilter();
}

void FiltreTachesProxyModel::setTypesActifs(const QSet<QString>& types)
{
    if (m_typesActifs == types)
        return;

    m_typesActifs = types;
    invalidateFilter();
}

void FiltreTachesProxyModel::setEtatsActifs(const std::set<Etat>& etats) {
    if (m_etatsActifs == etats)
        return;

    m_etatsActifs = etats;
    invalidateFilter();
}

void FiltreTachesProxyModel::setUniquementEnRetard(bool uniquementEnRetard) {
    if (m_uniquementEnRetard == uniquementEnRetard)
        return;

    m_uniquementEnRetard = uniquementEnRetard;
    invalidateFilter();
}

void FiltreTachesProxyModel::reinitialiserFiltres() {
    m_filtreTitre.clear();
    m_typesActifs.clear();
    m_etatsActifs.clear();
    m_uniquementEnRetard = false;
    invalidateFilter();
}

int FiltreTachesProxyModel::nombreFiltresActifs() const {
    int total = static_cast<int>(m_typesActifs.size() + m_etatsActifs.size());
    if (m_uniquementEnRetard)
        ++total;

    return total;
}

bool FiltreTachesProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const {
    if (!sourceModel())
        return true;


    const QModelIndex idxTitre = sourceModel()->index(sourceRow, ModeleElements::ColTitre, sourceParent);
    if (!idxTitre.isValid())
        return false;


    // 1. Filtre par titre (insensible à la casse)
    if (!m_filtreTitre.isEmpty())
    {
        const QString titre = idxTitre.data(Qt::DisplayRole).toString();
        if (!titre.contains(m_filtreTitre, Qt::CaseInsensitive))
            return false;
    }

    // 2. Filtre par type ("Tâche", "Chaîne", "Workflow")
    if (!m_typesActifs.isEmpty())
    {
        const QModelIndex idxType = sourceModel()->index(sourceRow, ModeleElements::ColType, sourceParent);
        const QString type = idxType.data(Qt::DisplayRole).toString();
        if (!m_typesActifs.contains(type))
            return false;
    }

    // 3. Filtre par état
    if (!m_etatsActifs.empty())
    {
        const Etat etat = idxTitre.data(ModeleElements::RoleEtatBrut).value<Etat>();
        if (m_etatsActifs.find(etat) == m_etatsActifs.end())
            return false;
    }

    // 4. Filtre "En retard uniquement"
    if (m_uniquementEnRetard)
    {
        const bool enRetard = idxTitre.data(ModeleElements::RoleEstEnRetard).toBool();
        if (!enRetard)
            return false;
    }

    return true;
}
