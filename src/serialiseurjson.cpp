/**
 * @file serialiseurjson.cpp
 * @brief Implémentation de la sérialisation/désérialisation JSON du modèle.
 * @author ASSOGBA Jean-Marie, BARRO Lamine
 */

#include "serialiseurjson.h"

#include "abstracttache.h"
#include "chainetaches.h"
#include "dependance.h"
#include "journal.h"
#include "modeleelements.h"
#include "planification.h"
#include "ressources.h"
#include "tache.h"
#include "tachecomposite.h"
#include "workflow.h"

#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <type_traits>
#include <vector>

namespace {

qint64 dureeEnSecondes(Duration d)
{
    if constexpr (std::is_arithmetic_v<Duration>) {
        return static_cast<qint64>(d);
    } else {
        return static_cast<qint64>(d.count());
    }
}

Duration secondesEnDuree(qint64 secondes)
{
    if constexpr (std::is_arithmetic_v<Duration>) {
        return static_cast<Duration>(secondes);
    } else {
        return Duration(secondes);
    }
}

QString etatVersChaine(Etat etat)
{
    switch (etat) {
    case Etat::EN_ATTENTE: return QStringLiteral("EN_ATTENTE");
    case Etat::EN_COURS:   return QStringLiteral("EN_COURS");
    case Etat::REUSSIE:    return QStringLiteral("REUSSIE");
    case Etat::ECHOUEE:    return QStringLiteral("ECHOUEE");
    case Etat::ANNULEE:    return QStringLiteral("ANNULEE");
    case Etat::IGNOREE:    return QStringLiteral("IGNOREE");
    }
    return QStringLiteral("EN_ATTENTE");
}

Etat chaineVersEtat(const QString& texte)
{
    if (texte == QLatin1String("EN_COURS"))   return Etat::EN_COURS;
    if (texte == QLatin1String("REUSSIE"))    return Etat::REUSSIE;
    if (texte == QLatin1String("ECHOUEE"))    return Etat::ECHOUEE;
    if (texte == QLatin1String("ANNULEE"))    return Etat::ANNULEE;
    if (texte == QLatin1String("IGNOREE"))    return Etat::IGNOREE;
    return Etat::EN_ATTENTE;
}

QString typePlanifVersChaine(TypePlanification type)
{
    return (type == TypePlanification::RECURRENTE)
    ? QStringLiteral("RECURRENTE")
    : QStringLiteral("PONCTUELLE");
}

TypePlanification chaineVersTypePlanif(const QString& texte)
{
    return (texte == QLatin1String("RECURRENTE"))
    ? TypePlanification::RECURRENTE
    : TypePlanification::PONCTUELLE;
}

QString conditionVersChaine(ConditionDependance cond)
{
    switch (cond) {
    case ConditionDependance::SUCCES:   return QStringLiteral("SUCCES");
    case ConditionDependance::ECHEC:    return QStringLiteral("ECHEC");
    case ConditionDependance::TERMINEE: return QStringLiteral("TERMINEE");
    }
    return QStringLiteral("SUCCES");
}

ConditionDependance chaineVersCondition(const QString& texte)
{
    if (texte == QLatin1String("ECHEC"))    return ConditionDependance::ECHEC;
    if (texte == QLatin1String("TERMINEE")) return ConditionDependance::TERMINEE;
    return ConditionDependance::SUCCES;
}

QJsonObject serialiserPlanification(const Planification& planif)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), typePlanifVersChaine(planif.gettype()));
    obj.insert(QStringLiteral("dateDebut"),
               planif.getdateDebut().isValid()
                   ? planif.getdateDebut().toString(Qt::ISODate)
                   : QString());
    obj.insert(QStringLiteral("frequence"), dureeEnSecondes(planif.getfrequence()));
    obj.insert(QStringLiteral("nbExecPrevues"), planif.getNbExecPrevues());
    obj.insert(QStringLiteral("nbExecutions"), planif.getNbExecutions());
    return obj;
}

Planification deserialiserPlanification(const QJsonObject& obj)
{
    const TypePlanification type = chaineVersTypePlanif(obj.value(QStringLiteral("type")).toString());
    const QString strDebut = obj.value(QStringLiteral("dateDebut")).toString();
    const QDateTime dateDebut = strDebut.isEmpty()
                                    ? QDateTime()
                                    : QDateTime::fromString(strDebut, Qt::ISODate);
    const Duration frequence = secondesEnDuree(obj.value(QStringLiteral("frequence")).toInteger(0));
    const int nbExecPrevues = obj.value(QStringLiteral("nbExecPrevues")).toInt(1);

    Planification planif(type, dateDebut, frequence, nbExecPrevues);
    planif.setNbExecPrevues(nbExecPrevues);

    const int nbExecutions = obj.value(QStringLiteral("nbExecutions")).toInt(0);
    for (int i = 0; i < nbExecutions; ++i) {
        planif.saveExecution();
    }

    return planif;
}

QJsonObject serialiserRessources(const Ressources& res)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("nombreMachines"), res.getNombreMachines());
    obj.insert(QStringLiteral("nombreCoeurs"), res.getNombreCoeurs());
    obj.insert(QStringLiteral("tempsMaximal"), dureeEnSecondes(res.getTempsMaximal()));
    return obj;
}

Ressources deserialiserRessources(const QJsonObject& obj)
{
    const int machines = obj.value(QStringLiteral("nombreMachines")).toInt(1);
    const int coeurs = obj.value(QStringLiteral("nombreCoeurs")).toInt(1);
    const Duration tempsMax = secondesEnDuree(obj.value(QStringLiteral("tempsMaximal")).toInteger(1200));
    return Ressources(machines, coeurs, tempsMax);
}

QJsonArray serialiserJournal(const Journal& journal)
{
    QJsonArray tab;
    for (const EntreeJournal& entree : journal.getEntrees()) {
        QJsonObject objEntree;
        objEntree.insert(QStringLiteral("heure"), entree.heure.toString(Qt::ISODate));
        objEntree.insert(QStringLiteral("message"), entree.message);
        tab.append(objEntree);
    }
    return tab;
}

void deserialiserJournal(const QJsonArray& tab, Journal& journal)
{
    journal.vider();
    for (const QJsonValue& val : tab) {
        if (!val.isObject()) {
            continue;
        }
        const QJsonObject objEntree = val.toObject();
        const QDateTime heure = QDateTime::fromString(
            objEntree.value(QStringLiteral("heure")).toString(), Qt::ISODate);
        const QString message = objEntree.value(QStringLiteral("message")).toString();
        journal.ajouterEntree(message, heure.isValid() ? heure : QDateTime::currentDateTime());
    }
}

} // namespace

QString SerialiseurJson::extensionParDefaut() const
{
    return QStringLiteral("json");
}

bool SerialiseurJson::sauvegarder(const ModeleElements& modele, const QString& chemin) const
{
    if (chemin.isEmpty())
        return false;

    QJsonArray tabElements;
    for (const auto& racine : modele.racines())
        if (racine)
            tabElements.append(serialiserElement(racine.get()));

    QJsonObject racineJson;
    racineJson.insert(QStringLiteral("format"), QStringLiteral("JobScheduler"));
    racineJson.insert(QStringLiteral("version"), 1);
    racineJson.insert(QStringLiteral("elements"), tabElements);

    QFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        return false;

    const QByteArray donnees = QJsonDocument(racineJson).toJson(QJsonDocument::Indented);
    return fichier.write(donnees) == donnees.size();
}

bool SerialiseurJson::charger(ModeleElements& modele, const QString& chemin) const
{
    if (chemin.isEmpty()) {
        return false;
    }

    QFile fichier(chemin);
    if (!fichier.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QJsonParseError erreurParse;
    const QJsonDocument doc = QJsonDocument::fromJson(fichier.readAll(), &erreurParse);
    if (erreurParse.error != QJsonParseError::NoError || !doc.isObject())
        return false;

    const QJsonObject racineJson = doc.object();
    if (!racineJson.contains(QStringLiteral("elements")) || !racineJson.value(QStringLiteral("elements")).isArray())
        return false;

    // Désérialisation complète en mémoire avant de modifier le modèle (garantit l'atomicité)
    const QJsonArray tabElements = racineJson.value(QStringLiteral("elements")).toArray();
    std::vector<std::unique_ptr<AbstractTache>> nouvellesRacines;
    nouvellesRacines.reserve(static_cast<std::size_t>(tabElements.size()));
    QHash<QString, AbstractTache*> indexParId;

    for (const QJsonValue& val : tabElements)
    {
        if (!val.isObject())
            return false;
        auto element = deserialiserElement(val.toObject(), indexParId);
        if (!element)
            return false;
        nouvellesRacines.push_back(std::move(element));
    }

    // Remplacement du modèle uniquement lorsque tout le JSON est valide
    modele.vider();
    for (auto& racine : nouvellesRacines)
        modele.ajouterTache(std::move(racine));

    return true;
}

QJsonObject SerialiseurJson::serialiserElement(const AbstractTache* element) const
{
    QJsonObject obj;
    if (!element)
        return obj;

    // Attributs communs (AbstractTache)
    obj.insert(QStringLiteral("id"), element->id());
    obj.insert(QStringLiteral("titre"), element->titre());
    obj.insert(QStringLiteral("description"), element->description());
    obj.insert(QStringLiteral("echeance"), element->echeance().isValid() ? element->echeance().toString(Qt::ISODate) : QString());
    obj.insert(QStringLiteral("etat"), etatVersChaine(element->getEtat()));
    obj.insert(QStringLiteral("planification"), serialiserPlanification(element->planification()));

    // Cas 1 : Tache (feuille)
    if (const auto* tache = dynamic_cast<const Tache*>(element)) {
        obj.insert(QStringLiteral("type"), QStringLiteral("Tache"));
        obj.insert(QStringLiteral("commande"), tache->commande());
        obj.insert(QStringLiteral("dureePrevue"), dureeEnSecondes(tache->dureePrevue()));
        obj.insert(QStringLiteral("dureeEcoulee"), dureeEnSecondes(tache->dureeEcoulee()));
        obj.insert(QStringLiteral("codeRetour"), tache->codeRetour());
        obj.insert(QStringLiteral("ressources"), serialiserRessources(tache->ressources()));
        obj.insert(QStringLiteral("journal"), serialiserJournal(tache->journal()));

        QJsonObject objParams;
        for (auto it = tache->parametres().constBegin(); it != tache->parametres().constEnd(); ++it) {
            objParams.insert(it.key(), it.value());
        }
        obj.insert(QStringLiteral("parametres"), objParams);
        return obj;
    }

    // Cas 2 : TacheComposite (ChaineTaches ou Workflow)
    if (const auto* composite = dynamic_cast<const TacheComposite*>(element))
    {
        const auto* wf = dynamic_cast<const Workflow*>(element);
        obj.insert(QStringLiteral("type"), wf ? QStringLiteral("Workflow") : QStringLiteral("ChaineTaches"));

        QJsonArray tabEnfants;
        for (const auto& enfant : composite->enfants())
            if (enfant)
                tabEnfants.append(serialiserElement(enfant.get()));
        obj.insert(QStringLiteral("enfants"), tabEnfants);

        if (wf)
        {
            QJsonArray tabDeps;
            for (const Dependance& dep : wf->dependances())
            {
                if (!dep.source() || !dep.destination())
                    continue;
                QJsonObject objDep;
                objDep.insert(QStringLiteral("sourceId"), dep.source()->id());
                objDep.insert(QStringLiteral("destinationId"), dep.destination()->id());
                objDep.insert(QStringLiteral("condition"), conditionVersChaine(dep.condition()));
                tabDeps.append(objDep);
            }
            obj.insert(QStringLiteral("dependances"), tabDeps);
        }
    }

    return obj;
}

std::unique_ptr<AbstractTache> SerialiseurJson::deserialiserElement(const QJsonObject& obj, QHash<QString, AbstractTache*>& indexParId) const
{
    const QString type = obj.value(QStringLiteral("type")).toString();
    const QString id = obj.value(QStringLiteral("id")).toString();
    const QString titre = obj.value(QStringLiteral("titre")).toString();
    const QString description = obj.value(QStringLiteral("description")).toString();
    const QString strEcheance = obj.value(QStringLiteral("echeance")).toString();
    const QDateTime echeance = strEcheance.isEmpty() ? QDateTime() : QDateTime::fromString(strEcheance, Qt::ISODate);

    std::unique_ptr<AbstractTache> element;

    if (type == QLatin1String("Tache"))
    {
        const QString commande = obj.value(QStringLiteral("commande")).toString();
        const Duration dureePrevue = secondesEnDuree(obj.value(QStringLiteral("dureePrevue")).toInteger(60));

        auto tache = std::make_unique<Tache>(titre, commande, dureePrevue, description, echeance, id);

        const qint64 dureeEcoulee = obj.value(QStringLiteral("dureeEcoulee")).toInteger(0);
        if (dureeEcoulee > 0)
            tache->avancerExecution(secondesEnDuree(dureeEcoulee));

        tache->setCodeRetour(obj.value(QStringLiteral("codeRetour")).toInt(-1));

        if (obj.value(QStringLiteral("ressources")).isObject())
            tache->setRessources(deserialiserRessources(obj.value(QStringLiteral("ressources")).toObject()));

        if (obj.value(QStringLiteral("journal")).isArray())
            deserialiserJournal(obj.value(QStringLiteral("journal")).toArray(), tache->journal());

        if (obj.value(QStringLiteral("parametres")).isObject())
            const QJsonObject objParams = obj.value(QStringLiteral("parametres")).toObject();
            for (auto it = objParams.constBegin(); it != objParams.constEnd(); ++it)
                tache->setParametre(it.key(), it.value().toString());

        element = std::move(tache);
    }
    else if (type == QLatin1String("ChaineTaches"))
    {
        auto chaine = std::make_unique<ChaineTaches>(titre, description, echeance, id);

        const QJsonArray tabEnfants = obj.value(QStringLiteral("enfants")).toArray();
        for (const QJsonValue& valEnfant : tabEnfants)
        {
            if (!valEnfant.isObject())
                return nullptr;
            auto enfant = deserialiserElement(valEnfant.toObject(), indexParId);
            if (!enfant)
                return nullptr;
            chaine->ajouterElement(std::move(enfant));
        }

        element = std::move(chaine);
    }
    else if (type == QLatin1String("Workflow"))
    {
        auto wf = std::make_unique<Workflow>(titre, description, echeance, id);

        // Passe 1 : reconstruire tous les enfants avant de résoudre les dépendances par ID
        const QJsonArray tabEnfants = obj.value(QStringLiteral("enfants")).toArray();
        for (const QJsonValue& valEnfant : tabEnfants)
        {
            if (!valEnfant.isObject())
                return nullptr;
            auto enfant = deserialiserElement(valEnfant.toObject(), indexParId);
            if (!enfant)
                return nullptr;
            wf->ajouterElement(std::move(enfant));
        }

        // Passe 2 : reconstruire les dépendances (rejet automatique d'un cycle par ajouterDependance)
        const QJsonArray tabDeps = obj.value(QStringLiteral("dependances")).toArray();
        for (const QJsonValue& valDep : tabDeps)
        {
            if (!valDep.isObject())
                continue;
            const QJsonObject objDep = valDep.toObject();
            const AbstractTache* src = indexParId.value(objDep.value(QStringLiteral("sourceId")).toString(), nullptr);
            const AbstractTache* dst = indexParId.value(objDep.value(QStringLiteral("destinationId")).toString(), nullptr);
            if (!src || !dst)
                continue;
            const ConditionDependance cond = chaineVersCondition(objDep.value(QStringLiteral("condition")).toString());
            wf->ajouterDependance(Dependance(src, dst, cond));
        }

        element = std::move(wf);
    }
    else
        return nullptr;

    // Attributs communs restaurés après construction
    element->setEtat(chaineVersEtat(obj.value(QStringLiteral("etat")).toString()));
    if (obj.value(QStringLiteral("planification")).isObject())
        element->setPlanification(deserialiserPlanification(obj.value(QStringLiteral("planification")).toObject()));

    indexParId.insert(element->id(), element.get());
    return element;
}