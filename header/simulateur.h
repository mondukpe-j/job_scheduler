#ifndef SIMULATEUR_H
#define SIMULATEUR_H

/**
 * @file Simulateur.h
 * @brief Moteur de simulation temporelle des éléments du modèle.
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include "journal.h"
#include "Types.h"
#include <QDateTime>
#include <QObject>
#include <QPointer>

class AbstractTache;
class ModeleElements;
class QTimer;

/**
 * @class Simulateur
 * @brief Pilote l'horloge simulée, l'avancement des tâches et la génération des journaux.
 */
class Simulateur : public QObject {
    Q_OBJECT

public:
    explicit Simulateur(ModeleElements* modele, QObject* parent = nullptr);
    ~Simulateur() override = default;

    QDateTime tempsSimule() const;
    double vitesse() const;
    bool estActif() const;

public slots:
    void demarrer();
    void mettreEnPause();
    void arreter();
    void setVitesse(double vitesse);
    void avancerTemps(Duration duree);
    void simulerExecution(AbstractTache* element);
    bool enregistrer(const QString& cheminFichier) const;

signals:
    void tempsSimuleModifie(const QDateTime& nouveauTemps);
    void etatSimulateurModifie(bool actif);
    void elementMisAJour(AbstractTache* element);
    void journalMisAJour(const QString& idTache, const EntreeJournal& entree);

private slots:
    void surTickTimer();

private:
    void avancerElementRecursif(AbstractTache* element, Duration delta);

    QDateTime m_tempsSimule;
    double m_vitesse = 1.0;
    bool m_actif = false;
    QPointer<ModeleElements> m_modele; // Observateur sûr (non-propriétaire)
    QTimer* m_timer = nullptr;         // Géré par l'arbre QObject (parent = this)
};
#endif // SIMULATEUR_H
