#ifndef TACHE_H
#define TACHE_H

/**
 * @file Tache.h
 * @brief Feuille du patron Composite représentant une tâche exécutable.
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include "abstracttache.h"
#include "journal.h"
#include "ressources.h"
#include <QMap>

/**
 * @class Tache
 * @brief Représente une unité d'exécution atomique avec commande, ressources et journal.
 */
class Tache : public AbstractTache {
public:
    Tache(const QString& titre,
          const QString& commande = QString(),
          Duration dureePrevue = Duration{60},
          const QString& description = QString(),
          const QDateTime& echeance = QDateTime(),
          const QString& id = QString());

    ~Tache() override = default;

    Duration dureePrevue() const;
    /** @return false (et rien ne change) si la durée est nulle ou négative. */
    bool setDureePrevue(Duration duree);

    Duration dureeEcoulee() const;
    void avancerExecution(Duration delta);
    void reinitialiserExecution();

    QString commande() const;
    void setCommande(const QString& commande);

    int codeRetour() const;
    void setCodeRetour(int codeRetour);

    const Ressources& ressources() const;
    Ressources& ressources();
    void setRessources(const Ressources& ressources);

    const Journal& journal() const;
    Journal& journal();

    const QMap<QString, QString>& parametres() const;
    void setParametre(const QString& cle, const QString& valeur);
    void supprimerParametre(const QString& cle);

    double getProgression() const override;
    QString typeElement() const override;

private:
    Duration m_dureePrevue{60};
    Duration m_dureeEcoulee{0};
    QString m_commande;
    int m_codeRetour = -1; // -1 : pas encore exécutée, 0 : réussie, > 0 : échec
    Ressources m_ressources;
    Journal m_journal;
    QMap<QString, QString> m_parametres;
};

#endif // TACHE_H
