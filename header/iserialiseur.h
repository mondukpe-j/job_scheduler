#ifndef ISERIALISEUR_H
#define ISERIALISEUR_H

/**
 * @file iserialiseur.h
 * @brief Interface abstraite d'import/export du modèle (JSON et format personnalisé XML).
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include <QString>

class ModeleElements;

/**
 * @class ISerialiseur
 * @brief Contrat commun pour les sérialiseurs concrets (SerialiseurJson, SerialiseurXml).
 *
 * Met en œuvre le patron Stratégie afin de découpler ModeleElements des différents formats
 * de persistance sur disque.
 */
class ISerialiseur {
public:
    /**
     * @brief Destructeur virtuel par défaut garantissant la libération polymorphique des sous-classes.
     */
    virtual ~ISerialiseur() = default;

    /**
     * @brief Exporte l'intégralité du modèle vers un fichier sur disque.
     * @param modele Modèle contenant l'arborescence à sauvegarder.
     * @param chemin Chemin complet du fichier de destination.
     * @return true si l'écriture s'est déroulée sans erreur, false sinon.
     */
    virtual bool sauvegarder(const ModeleElements& modele, const QString& chemin) const = 0;

    /**
     * @brief Importe un fichier sur disque et remplace le contenu du modèle.
     * @param modele Modèle cible à peupler avec les éléments chargés.
     * @param chemin Chemin complet du fichier source.
     * @return true si la lecture et la reconstruction ont réussi, false sinon.
     */
    virtual bool charger(ModeleElements& modele, const QString& chemin) const = 0;

    /**
     * @brief Retourne l'extension de fichier par défaut associée à ce format (sans point).
     * @return Extension attendue (ex. "json" ou "task").
     */
    virtual QString extensionParDefaut() const = 0;
};

#endif // ISERIALISEUR_H