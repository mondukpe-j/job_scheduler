#include "workflow.h"

#include <QHash>
#include <algorithm>
#include <functional>

/**
 * @file workflow.cpp
 * @brief Implémentation de la classe Workflow.
 * @author ASSOGBA Jean-Marie
 */

bool Workflow::supprimerElement(AbstractTache* element) {
    // on supprime un  element  avec  toutes ses dépendances associées
    nettoyerDependancesDe(element); // d'abord les dépendances, pour ne pas garder de pointeur vers un élément détruit
    return TacheComposite::supprimerElement(element);
}

bool Workflow::ajouterDependance(const Dependance& dependance) {
    //on verifie  que l'origine et la destination ne sont pas nulles
    if (!dependance.source() || !dependance.destination()) {
        return false; // source ou destination nulles
    }
    // source et destination doivent être des enfants directs de ce workflow
    if (indexDeEnfant(dependance.source()) == -1 || indexDeEnfant(dependance.destination()) == -1) {
        return false;
    }
    // un élément ne peut pas s'attendre lui-même
    if (dependance.source() == dependance.destination()) {
        return false;
    }
    // pas de doublon
    for (const auto& d : m_dependances) {
        if (d.source() == dependance.source() && d.destination() == dependance.destination()) {
            return false;
        }
    }
    // on l'ajoute, puis on la retire si elle crée un cycle
    m_dependances.push_back(dependance);
    if (contientCycle()) {
        m_dependances.pop_back();
        return false; // cycle : refusé
    }
    return true;
}

bool Workflow::supprimerDependance(const AbstractTache* source, const AbstractTache* destination) {
    auto it = std::remove_if(m_dependances.begin(), m_dependances.end(),
                             [source, destination](const Dependance& d) {
                                 return d.source() == source && d.destination() == destination;
                             });
    if (it != m_dependances.end()) {
        m_dependances.erase(it, m_dependances.end());
        return true;
    }
    return false;
}

void Workflow::nettoyerDependancesDe(const AbstractTache* tache) {
    auto it = std::remove_if(m_dependances.begin(), m_dependances.end(),
                             [tache](const Dependance& d) {
                                 return d.source() == tache || d.destination() == tache;
                             });
    m_dependances.erase(it, m_dependances.end());
}

const std::vector<Dependance>& Workflow::dependances() const {
    return m_dependances;
}

bool Workflow::contientCycle() const {
    //On cherche ici  a  detecter  si un  cycle  existe
    //dasn  les dependances  du workflow
    /* Si  on consifère  qu'une  dépendance  est une arête  orientée  dasn  
    un graphe , on  peut  utiliser  l'algorithme  de détection  de cycle  DFS à  trois  couleurs, 
    le blanc, le gris et  le noir. 
    Comment  fonctionnne  t il  ?
    1. On marque tous les nœuds comme blancs (non visités).
    Le gris  sera utilisé pour les nœuds en cours de visite et 
    le noir pour les nœuds complètement visités.
    2. On parcourt chaque nœud du graphe. Si depuis un noeud blanc, 
    on rencontre un nœud gris, cela signifie qu'il y a un cycle.
    3. Si  le noeud est noir, on l'ignore, (déjà exploré)
    4. Si  le noeud est blanc, on le marque gris et on explore ses voisins.
    5. Après avoir exploré tous les voisins, on marque le nœud comme noir.
    6. Si on termine le parcours sans rencontrer de nœud gris, il n'y a pas de cycle.
    */

    QHash<const AbstractTache*, int> couleur; // 0 = blanc, 1 = gris, 2 = noir
    for (const auto& dependance : m_dependances) {
        couleur[dependance.source()] = 0;
        couleur[dependance.destination()] = 0;
    }

    // Implémentation de l'algorithme
    // std::function permet à la lambda de s'appeler elle-même (récursivité)
    std::function<bool(const AbstractTache*)> dfs = [&](const AbstractTache* tache) {
        couleur[tache] = 1; // gris
        for (const auto& dependance : m_dependances) {
            if (dependance.source() == tache) {
                const AbstractTache* voisin = dependance.destination();
                if (couleur[voisin] == 1) {
                    return true; // cycle détecté
                }
                if (couleur[voisin] == 0 && dfs(voisin)) {
                    return true; // cycle détecté dans le voisin
                }
            }
        }
        couleur[tache] = 2; // noir
        return false;
    };

    // on lance le parcours depuis chaque nœud encore blanc
    const QList<const AbstractTache*> noeuds = couleur.keys(); // copie : dfs modifie couleur pendant le parcours
    for (const AbstractTache* noeud : noeuds) {
        if (couleur.value(noeud) == 0 && dfs(noeud)) {
            return true;
        }
    }
    return false; // aucun nœud gris rencontré : pas de cycle
}

bool Workflow::peutDemarrerEnfant(const AbstractTache* enfant) const {
    // un enfant peut démarrer si toutes ses dépendances sont satisfaites
    if (indexDeEnfant(enfant) == -1) {
        return false; // pas un enfant de ce workflow
    }
    for (const auto& dependance : m_dependances) {
        if (dependance.destination() == enfant) {
            if (!dependance.estSatisfaite()) {
                return false; // une dépendance n'est pas satisfaite
            }
        }
    }
    return true; // toutes les dépendances sont satisfaites
}

QString Workflow::typeElement() const {
    return QStringLiteral("Workflow");
}
