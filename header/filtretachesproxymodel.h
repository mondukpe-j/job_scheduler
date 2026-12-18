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

class FiltreTachesProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit FiltreTachesProxyModel(QObject* parent = nullptr);

    void setFiltreTitre(const QString& texte);
    void setTypesActifs(const QSet<QString>& types);
    void setEtatsActifs(const std::set<Etat>& etats);
    void setUniquementEnRetard(bool uniquementEnRetard);
    void reinitialiserFiltres();

    int nombreFiltresActifs() const;

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    QString m_filtreTitre;
    QSet<QString> m_typesActifs;       // Vide = tous les types
    std::set<Etat> m_etatsActifs;      // Vide = tous les états
    bool m_uniquementEnRetard = false;
};

#endif // FILTRETACHESPROXYMODEL_H
