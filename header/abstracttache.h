#ifndef ABSTRACTTACHE_H
#define ABSTRACTTACHE_H

/**
 * @file abstracttache.h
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
    /**
     * @brief Constructeur de la tâche abstraite.
     * @param titre Le titre de la tâche.
     * @param description La description de la tâche.
     * @param echeance L'échéance de la tâche.
     * @param id L'identifiant de la tâche.
     */
    AbstractTache(const QString& titre,
                  const QString& description = QString(),
                  const QDateTime& echeance = QDateTime(),
                  const QString& id = QString());
    /**
     * @brief Destructeur virtuel.
     */
    virtual ~AbstractTache() = default;
    
    
    AbstractTache(const AbstractTache&) = delete;

    
    AbstractTache& operator=(const AbstractTache&) = delete;

    // Accesseurs et mutateurs
    /**
     * @brief Retourne l'identifiant de la tâche.
     * @return L'identifiant de la tâche.
     */
    QString id() const;
    /**
     * @brief Retourne le titre de la tâche.
     * @return Le titre de la tâche.
     */
    QString titre() const;
    /**
     * @brief Définit le titre de la tâche.
     * @param titre Le titre de la tâche.
     * @return true si le titre est accepté, false si le titre est vide (rien ne change).
     */
    bool setTitre(const QString& titre);

    /**
     * @brief Retourne la description de la tâche.
     * @return La description de la tâche.
     */
    QString description() const;
    /**
     * @brief Définit la description de la tâche.
     * @param description La description de la tâche.
     */
    void setDescription(const QString& description);
    
    /**
     * @brief Retourne l'échéance de la tâche.
     * @return L'échéance de la tâche.
     */
    QDateTime echeance() const;
    /**
     * @brief Définit l'échéance de la tâche.
     * @param echeance L'échéance de la tâche.
     */
    void setEcheance(const QDateTime& echeance);
    /**
     * @brief Retourne l'état de la tâche.
     * @return L'état de la tâche.
     */
    Etat getEtat() const;
    /**
     * @brief Définit l'état de la tâche.
     * @param etat L'état de la tâche.
     */
    void setEtat(Etat etat);

    /**
     * @brief Retourne la planification de la tâche.
     * @return La planification de la tâche.
     */
    const Planification& planification() const;
    /**
     * @brief Retourne la planification de la tâche.
     * @return La planification de la tâche.
     */
    Planification& planification();
    /**
     * @brief Définit la planification de la tâche.
     * @param planification La planification de la tâche.
     */
    void setPlanification(const Planification& planification);

    /**
     * @brief Retourne le parent de la tâche.
     * @return Le parent de la tâche, ou nullptr si la tâche n'a pas de parent.
     */
    TacheComposite* parent() const;

    /**
     * @brief Définit le parent de la tâche.
     * @param parent Le parent de la tâche.
     */
    void setParent(TacheComposite* parent);

    /**
     * @brief Retourne la progression de la tâche.
     * @return La progression de la tâche en pourcentage (0.0 à 100.0).
     */
    virtual double getProgression() const = 0;

    /**
     * @brief Retourne le type de l'élément.
     * @return Le type de l'élément.
     */
    virtual QString typeElement() const = 0;
    /**
     * @brief Vérifie si la tâche est en retard par rapport à une date de référence.
     * @param dateRef La date de référence pour le calcul du retard.
     * @return true si la tâche est en retard, false sinon.
     */
    bool estEnRetard(const QDateTime& dateRef = QDateTime::currentDateTime()) const;

    /**
     * @brief Annule la tâche : son état passe à ANNULEE.
     */
    virtual void annuler();

    /**
     * @brief Vérifie si la tâche peut démarrer.
     * @return true si la tâche peut démarrer, false sinon.
     */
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
