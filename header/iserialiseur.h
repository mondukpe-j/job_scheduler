#ifndef ISERIALISEUR_H
#define ISERIALISEUR_H

/**
 * @file ISerialiseur.h
 * @brief Interface abstraite d'import/export du modèle (JSON et format personnalisé).
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include <QString>

class ModeleElements;

/**
 * @class ISerialiseur
 * @brief Contrat pour les sérialiseurs concrets (SerialiseurJson, SerialiseurPerso).
 */
class ISerialiseur {
public:
    virtual ~ISerialiseur() = default;

    virtual bool sauvegarder(const ModeleElements& modele, const QString& chemin) const = 0;
    virtual bool charger(ModeleElements& modele, const QString& chemin) const = 0;
    virtual QString extensionParDefaut() const = 0;
};

#endif // ISERIALISEUR_H
