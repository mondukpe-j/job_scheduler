#include "tache.h"

#include <algorithm>

/**
 * @file tache.cpp
 * @brief Implémentation de la classe Tache.
 * @author ASSOGBA Jean-Marie
 */

Tache::Tache(const QString& titre,
             const QString& commande,
             Duration dureePrevue,
             const QString& description,
             const QDateTime& echeance,
             const QString& id)
    : AbstractTache(titre, description, echeance, id) // la classe mère asstract  gère titre, id, échéance
{
    setCommande(commande);
    setDureePrevue(dureePrevue); // durée invalide refusée : la valeur par défaut (60 s) reste
}

Duration Tache::dureePrevue() const {
    return m_dureePrevue;
}

bool Tache::setDureePrevue(Duration duree) {
    if(duree > Duration{0}) { // une durée nulle rendrait la progression impossible
        m_dureePrevue = duree;
        return true;
    }
    return false;
}

Duration Tache::dureeEcoulee() const {
    return m_dureeEcoulee;
}

void Tache::avancerExecution(Duration delta) {
    if(delta >= Duration{0}) { //verification positivité
        m_dureeEcoulee = std::min(m_dureeEcoulee + delta, m_dureePrevue); // sans dépasser la durée prévue
    }
}

void Tache::reinitialiserExecution() {
    m_dureeEcoulee = Duration{0};
    m_codeRetour = -1; // de nouveau « pas encore exécutée »
}

QString Tache::commande() const {
    return m_commande;
}

void Tache::setCommande(const QString& commande) {
    m_commande = commande;
}

int Tache::codeRetour() const {
    return m_codeRetour;
}

void Tache::setCodeRetour(int code) {
    m_codeRetour = code;
}

const Ressources& Tache::ressources() const {
    return m_ressources;
}

Ressources& Tache::ressources() {
    return m_ressources;
}

void Tache::setRessources(const Ressources& ressources) {
    m_ressources = ressources;
}

const Journal& Tache::journal() const {
    return m_journal;
}

Journal& Tache::journal() {
    return m_journal;
}

const QMap<QString, QString>& Tache::parametres() const {
    return m_parametres;
}

void Tache::setParametre(const QString& cle, const QString& valeur) {
    m_parametres[cle] = valeur;
}

void Tache::supprimerParametre(const QString& cle) {
    m_parametres.remove(cle);
}

double Tache::getProgression() const {
    if (m_dureePrevue == Duration{0}) {
        return 0.0; // Éviter la division par zéro
    }
    const double ratio = static_cast<double>(m_dureeEcoulee.count()) / m_dureePrevue.count();
    return std::clamp(ratio * 100.0, 0.0, 100.0); // pourcentage entre 0 et 100
}

QString Tache::typeElement() const {
    return QStringLiteral("Tâche");
}


