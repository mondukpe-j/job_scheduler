#ifndef TACHE_H
#define TACHE_H

/**
 * @file tache.h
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

     /**
      * @brief Constructeur de la tâche.
      * @param titre Le titre de la tâche.
      * @param commande La commande à exécuter.
      * @param dureePrevue La durée prévue pour l'exécution de la tâche.
      * @param description La description de la tâche.
      * @param echeance L'échéance de la tâche.
      * @param id L'identifiant de la tâche.
      */
    Tache(const QString& titre,
          const QString& commande = QString(),
          Duration dureePrevue = Duration{60},
          const QString& description = QString(),
          const QDateTime& echeance = QDateTime(),
          const QString& id = QString());
    /**
     * @brief Destructeur.
     */
    ~Tache() override = default;

    /**
     * @brief Retourne la durée prévue de la tâche.
     * @return La durée prévue de la tâche.
     */
    Duration dureePrevue() const;

    /**
     * @brief Définit la durée prévue de la tâche.
     * @param duree La durée prévue de la tâche.
     * @return true si la durée est acceptée, false (et rien ne change) si la durée est nulle ou négative.
     */
    bool setDureePrevue(Duration duree);
    /**
     * @brief Retourne la durée écoulée de la tâche.
     * @return La durée écoulée de la tâche.
     */
    Duration dureeEcoulee() const;
    /**
     * @brief Avance l'exécution de la tâche.
     * @param delta La durée à ajouter à l'exécution.
     */
    void avancerExecution(Duration delta);
    /**
     * @brief Réinitialise l'exécution de la tâche.
     * @details  Remet la durée écoulée à zéro.
     */
    void reinitialiserExecution();
    /**
     * @brief Retourne la commande de la tâche.
     * @return La commande de la tâche.
     */
    QString commande() const;

    /**
     * @brief Définit la commande de la tâche.
     * @param commande La commande de la tâche.
     */
    void setCommande(const QString& commande);

    /**
     * @brief Retourne le code de retour de la tâche.
     * @return Le code de retour de la tâche.
     */
    int codeRetour() const;

    /**
     * @brief Définit le code de retour de la tâche.
     * @param codeRetour Le code de retour de la tâche.
     */
    void setCodeRetour(int codeRetour);

    /**
     * @brief Retourne les ressources de la tâche.
     * @return Les ressources de la tâche.
     */
    const Ressources& ressources() const;

    /**
     * @brief Retourne les ressources de la tâche.
     * @return Les ressources de la tâche.
     */
    Ressources& ressources();

    /**
     * @brief Définit les ressources de la tâche.
     * @param ressources Les ressources de la tâche.
     */
    void setRessources(const Ressources& ressources);
    /**
     * @brief Retourne le journal de la tâche.
     * @return Le journal de la tâche.
     */
    const Journal& journal() const;
    /**
     * @brief Retourne le journal de la tâche.
     * @return Le journal de la tâche.
     */
    Journal& journal();
    /**
     * @brief Retourne les paramètres de la tâche.
     * @return Les paramètres de la tâche.
     */
    const QMap<QString, QString>& parametres() const;
    /**
     * @brief Définit un paramètre de la tâche.
     * @param cle La clé du paramètre.
     * @param valeur La valeur du paramètre.
     */
    void setParametre(const QString& cle, const QString& valeur);
    /**
     * @brief Supprime un paramètre de la tâche.
     * @param cle La clé du paramètre à supprimer.
     */
    void supprimerParametre(const QString& cle);
    /**
     * @brief Retourne la progression de la tâche.
     * @return La progression de la tâche.
     */
    double getProgression() const override;
    /**
     * @brief Retourne le type d'élément de la tâche.
     * @return Le type d'élément de la tâche.
     */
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
