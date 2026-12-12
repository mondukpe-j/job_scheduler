#ifndef ABSTRACTTACHE_H
#define ABSTRACTTACHE_H

/**
 * @file AbstractTache.h
 * @brief Classe abstraite racine de tous les éléments du modèle (Composite).
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include "planification.h"
#include "Types.h"
#include <QDateTime>
#include <QString>

class TacheComposite;

/**
 * @class AbstractTache
 * @brief Interface et attributs communs aux tâches simples, chaînes et workflows.
 */
class AbstractTache {
public:
    AbstractTache(const QString& titre,
                  const QString& description = QString(),
                  const QDateTime& echeance = QDateTime(),
                  const QString& id = QString());

    virtual ~AbstractTache() = default;

    AbstractTache(const AbstractTache&) = delete;
    AbstractTache& operator=(const AbstractTache&) = delete;

    // Accesseurs et mutateurs
    QString id() const;
    QString titre() const;
    /** @return false (et rien ne change) si le titre est vide. */
    bool setTitre(const QString& titre);

    QString description() const;
    void setDescription(const QString& description);

    QDateTime echeance() const;
    void setEcheance(const QDateTime& echeance);

    Etat getEtat() const;
    void setEtat(Etat etat);

    const Planification& planification() const;
    Planification& planification();
    void setPlanification(const Planification& planification);

    TacheComposite* parent() const;
    void setParent(TacheComposite* parent);

    // Méthodes métier du diagramme
    /** @return Progression comprise entre 0.0 et 100.0. */
    virtual double getProgression() const = 0;

    /** @return Type textuel de l'élément ("Tâche", "Chaîne", "Workflow"). */
    virtual QString typeElement() const = 0;

    bool estEnRetard(const QDateTime& dateRef = QDateTime::currentDateTime()) const;
    virtual void annuler();
    virtual bool peutDemarrer() const;

protected:
    QString m_id; // Identifiant unique de la tâche, fixé par le constructeur
    QString m_titre = QStringLiteral("Tâche sans titre"); // titre par défaut si le titre fourni est vide
    QString m_description = QString();
    QDateTime m_echeance = QDateTime();
    Etat m_etat = Etat::EN_ATTENTE;
    Planification m_planification = Planification();
    TacheComposite* m_parent = nullptr; // Pointeur observateur (non-propriétaire)
};

#endif // ABSTRACTTACHE_H
