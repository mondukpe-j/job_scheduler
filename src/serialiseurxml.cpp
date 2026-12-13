/**
 * @file serialiseurxml.cpp
 * @brief Implémentation de la sérialisation/désérialisation XML (.task) du modèle.
 * @author BARRO Lamine
 */

#include "serialiseurxml.h"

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
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <type_traits>
#include <utility>

namespace {

qint64 dureeEnSecondes(Duration d)
{
   return static_cast<qint64>(d.count());
}

Duration secondesEnDuree(qint64 secondes)
{
    if constexpr (std::is_arithmetic_v<Duration>)
        return static_cast<Duration>(secondes);
    else
        return Duration(secondes);
}

QString etatVersChaine(Etat etat)
{
    switch (etat) {
    case Etat::EN_ATTENTE:
        return QStringLiteral("EN_ATTENTE");
    case Etat::EN_COURS:
        return QStringLiteral("EN_COURS");
    case Etat::REUSSIE:
        return QStringLiteral("REUSSIE");
    case Etat::ECHOUEE:
        return QStringLiteral("ECHOUEE");
    case Etat::ANNULEE:
        return QStringLiteral("ANNULEE");
    case Etat::IGNOREE:
        return QStringLiteral("IGNOREE");
    }
    return QStringLiteral("EN_ATTENTE");
}

Etat chaineVersEtat(const QString& texte)
{
    const QString u = texte.trimmed().toUpper();
    if (u == QLatin1String("EN_COURS"))
        return Etat::EN_COURS;
    if (u == QLatin1String("REUSSIE"))  return Etat::REUSSIE;
    if (u == QLatin1String("ECHOUEE"))
        return Etat::ECHOUEE;
    if (u == QLatin1String("ANNULEE"))
        return Etat::ANNULEE;
    if (u == QLatin1String("IGNOREE"))
        return Etat::IGNOREE;

    return Etat::EN_ATTENTE;
}

QString typePlanifVersChaine(TypePlanification type)
{
    return (type == TypePlanification::RECURRENTE) ? QStringLiteral("RECURRENTE") : QStringLiteral("PONCTUELLE");
}

TypePlanification chaineVersTypePlanif(const QString& texte)
{
    return (texte.trimmed().toUpper() == QLatin1String("RECURRENTE")) ? TypePlanification::RECURRENTE : TypePlanification::PONCTUELLE;
}

QString conditionVersChaine(ConditionDependance cond)
{
    switch (cond)
    {
    case ConditionDependance::SUCCES:
        return QStringLiteral("REUSSIE");
    case ConditionDependance::ECHEC:
        return QStringLiteral("ECHOUEE");
    case ConditionDependance::TERMINEE:
        return QStringLiteral("FIN");
    }
    return QStringLiteral("REUSSIE");
}

ConditionDependance chaineVersCondition(const QString& texte)
{
    const QString u = texte.trimmed().toUpper();
    if (u == QLatin1String("ECHOUEE") || u == QLatin1String("ECHEC"))
        return ConditionDependance::ECHEC;
    if (u == QLatin1String("FIN") || u == QLatin1String("TERMINEE"))
        return ConditionDependance::TERMINEE;
    return ConditionDependance::SUCCES;
}

void ecrireRessources(QXmlStreamWriter& writer, const Ressources& res)
{
    writer.writeStartElement(QStringLiteral("ressources"));
    writer.writeTextElement(QStringLiteral("machines"), QString::number(res.getNombreMachines()));
    writer.writeTextElement(QStringLiteral("coeurs"), QString::number(res.getNombreCoeurs()));
    writer.writeTextElement(QStringLiteral("tempsMaximal"), QString::number(dureeEnSecondes(res.getTempsMaximal())));
    writer.writeEndElement();
}

Ressources lireRessources(QXmlStreamReader& reader)
{
    int machines = 1;
    int coeurs = 1;
    qint64 tempsMax = 1200;

    while (reader.readNextStartElement()) {
        const QStringView nom = reader.name();
        if (nom == QLatin1String("machines"))
            machines = reader.readElementText().trimmed().toInt();
        else if (nom == QLatin1String("coeurs"))
            coeurs = reader.readElementText().trimmed().toInt();
        else if (nom == QLatin1String("tempsMaximal"))
            tempsMax = reader.readElementText().trimmed().toLongLong();
        else
            reader.skipCurrentElement();
    }

    return Ressources(machines, coeurs, secondesEnDuree(tempsMax));
}

void ecrirePlanification(QXmlStreamWriter& writer, const Planification& planif)
{
    writer.writeStartElement(QStringLiteral("planification"));
    writer.writeTextElement(QStringLiteral("type"), typePlanifVersChaine(planif.gettype()));
    if (planif.getdateDebut().isValid())
        writer.writeTextElement(QStringLiteral("dateDebut"), planif.getdateDebut().toString(Qt::ISODate));
    if (dureeEnSecondes(planif.getfrequence()) > 0)
        writer.writeTextElement(QStringLiteral("frequence"), QString::number(dureeEnSecondes(planif.getfrequence())));
    if (planif.getNbExecPrevues() != 1)
        writer.writeTextElement(QStringLiteral("nbExecPrevues"), QString::number(planif.getNbExecPrevues()));
    if (planif.getNbExecutions() > 0)
        writer.writeTextElement(QStringLiteral("nbExecutions"), QString::number(planif.getNbExecutions()));
    writer.writeEndElement();
}

Planification lirePlanification(QXmlStreamReader& reader)
{
    TypePlanification type = TypePlanification::PONCTUELLE;
    QDateTime dateDebut = QDateTime::currentDateTime();
    qint64 frequence = 0;
    int nbExecPrevues = 1;
    int nbExecutions = 0;

    while (reader.readNextStartElement())
    {
        const QStringView nom = reader.name();
        if (nom == QLatin1String("type"))
            type = chaineVersTypePlanif(reader.readElementText());
        else if (nom == QLatin1String("dateDebut"))
        {
            const QDateTime dt = QDateTime::fromString(reader.readElementText().trimmed(), Qt::ISODate);
            if (dt.isValid())
                dateDebut = dt;
        }
        else if (nom == QLatin1String("frequence"))
            frequence = reader.readElementText().trimmed().toLongLong();
        else if (nom == QLatin1String("nbExecPrevues"))
            nbExecPrevues = reader.readElementText().trimmed().toInt();
        else if (nom == QLatin1String("nbExecutions"))
            nbExecutions = reader.readElementText().trimmed().toInt();
        else
            reader.skipCurrentElement();
    }

    Planification planif(type, dateDebut, secondesEnDuree(frequence), nbExecPrevues);
    planif.setNbExecPrevues(nbExecPrevues);
    for (int i = 0; i < nbExecutions; ++i)
        planif.saveExecution();

    return planif;
}

void ecrireJournal(QXmlStreamWriter& writer, const Journal& journal)
{
    if (journal.estVide())
        return;

    writer.writeStartElement(QStringLiteral("journal"));
    for (const EntreeJournal& entree : journal.getEntrees())
    {
        writer.writeStartElement(QStringLiteral("entree"));
        writer.writeAttribute(QStringLiteral("heure"), entree.heure.toString(Qt::ISODate));
        writer.writeCharacters(entree.message);
        writer.writeEndElement();
    }
    writer.writeEndElement();
}

void lireJournal(QXmlStreamReader& reader, Journal& journal)
{
    journal.vider();
    while (reader.readNextStartElement()) {
        if (reader.name() == QLatin1String("entree"))
        {
            const QString strHeure = reader.attributes().value(QStringLiteral("heure")).toString();
            const QDateTime heure = QDateTime::fromString(strHeure, Qt::ISODate);
            const QString message = reader.readElementText();
            journal.ajouterEntree(message, heure.isValid() ? heure : QDateTime::currentDateTime());
        }
        else
            reader.skipCurrentElement();
    }
}

void ecrireParametres(QXmlStreamWriter& writer, const QMap<QString, QString>& parametres)
{
    if (parametres.isEmpty())
        return;

    writer.writeStartElement(QStringLiteral("parametres"));
    for (auto it = parametres.constBegin(); it != parametres.constEnd(); ++it)
    {
        writer.writeEmptyElement(QStringLiteral("parametre"));
        writer.writeAttribute(QStringLiteral("cle"), it.key());
        writer.writeAttribute(QStringLiteral("valeur"), it.value());
    }
    writer.writeEndElement();
}

void lireParametres(QXmlStreamReader& reader, Tache& tache)
{
    while (reader.readNextStartElement()) {
        if (reader.name() == QLatin1String("parametre"))
        {
            const QXmlStreamAttributes attrs = reader.attributes();
            const QString cle = attrs.value(QStringLiteral("cle")).toString();
            const QString valeur = attrs.value(QStringLiteral("valeur")).toString();
            if (!cle.isEmpty())
                tache.setParametre(cle, valeur);
            reader.skipCurrentElement();
        }
        else
            reader.skipCurrentElement();
    }
}

void ecrireDependancesEntrantes(QXmlStreamWriter& writer, const AbstractTache* element, const Workflow* workflowParent)
{
    if (!workflowParent || !element)
        return;

    for (const Dependance& dep : workflowParent->dependances())
        if (dep.destination() == element && dep.source() != nullptr)
        {
            writer.writeEmptyElement(QStringLiteral("dependance"));
            writer.writeAttribute(QStringLiteral("source"), dep.source()->id());
            writer.writeAttribute(QStringLiteral("condition"), conditionVersChaine(dep.condition()));
        }
}

} // namespace

QString SerialiseurXml::extensionParDefaut() const
{
    return QStringLiteral("task");
}

bool SerialiseurXml::sauvegarder(const ModeleElements& modele, const QString& chemin) const
{
    if (chemin.isEmpty())
        return false;

    QFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        return false;

    QXmlStreamWriter writer(&fichier);
    writer.setAutoFormatting(true);
    writer.setAutoFormattingIndent(4);

    writer.writeStartDocument();
    writer.writeStartElement(QStringLiteral("gestionnaire"));

    for (const auto& racine : modele.racines())
        if (racine)
            ecrireElement(writer, racine.get(), nullptr);

    writer.writeEndElement(); // </gestionnaire>
    writer.writeEndDocument();

    return !writer.hasError() && fichier.error() == QFileDevice::NoError;
}

bool SerialiseurXml::charger(ModeleElements& modele, const QString& chemin) const
{
    if (chemin.isEmpty())
        return false;

    QFile fichier(chemin);
    if (!fichier.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QXmlStreamReader reader(&fichier);
    if (!reader.readNextStartElement() || reader.name() != QLatin1String("gestionnaire"))
        return false;

    std::vector<std::unique_ptr<AbstractTache>> nouvellesRacines;
    QHash<QString, AbstractTache*> indexParId;
    std::vector<DependanceEnAttente> dependancesEnAttente;

    // Passe 1 : lecture et reconstruction de toute l'arborescence en mémoire
    while (reader.readNextStartElement())
    {
        auto element = lireElement(reader, nullptr, indexParId, dependancesEnAttente);
        if (!element)
            return false;

        nouvellesRacines.push_back(std::move(element));
    }

    if (reader.hasError())
        return false;

    // Passe 2 : résolution des dépendances une fois tous les éléments indexés par ID
    for (const DependanceEnAttente& dep : dependancesEnAttente)
    {
        if (!dep.workflow)
            continue;

        const AbstractTache* src = indexParId.value(dep.sourceId, nullptr);
        const AbstractTache* dst = indexParId.value(dep.destinationId, nullptr);
        if (src && dst)
            dep.workflow->ajouterDependance(Dependance(src, dst, dep.condition));
    }

    // Remplacement atomique du modèle
    modele.vider();
    for (auto& racine : nouvellesRacines)
        modele.ajouterTache(std::move(racine));

    return true;
}

void SerialiseurXml::ecrireElement(QXmlStreamWriter& writer, const AbstractTache* element, const Workflow* workflowParent) const
{
    if (!element)
        return;

    // Cas 1 : Tache (feuille)
    if (const auto* tache = dynamic_cast<const Tache*>(element))
    {
        writer.writeStartElement(QStringLiteral("tache"));
        writer.writeAttribute(QStringLiteral("id"), tache->id());
        writer.writeAttribute(QStringLiteral("titre"), tache->titre());

        if (!tache->description().isEmpty())
            writer.writeTextElement(QStringLiteral("description"), tache->description());

        if (tache->echeance().isValid())
            writer.writeTextElement(QStringLiteral("echeance"), tache->echeance().toString(Qt::ISODate));

        writer.writeTextElement(QStringLiteral("duree"), QString::number(dureeEnSecondes(tache->dureePrevue())));
        writer.writeTextElement(QStringLiteral("statut"), etatVersChaine(tache->getEtat()));

        if (dureeEnSecondes(tache->dureeEcoulee()) > 0)
            writer.writeTextElement(QStringLiteral("dureeEcoulee"), QString::number(dureeEnSecondes(tache->dureeEcoulee())));

        if (!tache->commande().isEmpty())
            writer.writeTextElement(QStringLiteral("commande"), tache->commande());

        if (tache->codeRetour() >= 0)
            writer.writeTextElement(QStringLiteral("codeRetour"), QString::number(tache->codeRetour()));

        ecrireRessources(writer, tache->ressources());
        ecrirePlanification(writer, tache->planification());
        ecrireParametres(writer, tache->parametres());
        ecrireJournal(writer, tache->journal());
        ecrireDependancesEntrantes(writer, tache, workflowParent);

        writer.writeEndElement(); // </tache>
        return;
    }

    // Cas 2 : Conteneur (Workflow ou ChaineTaches)
    if (const auto* composite = dynamic_cast<const TacheComposite*>(element))
    {
        const auto* wf = dynamic_cast<const Workflow*>(element);
        writer.writeStartElement(wf ? QStringLiteral("workflow") : QStringLiteral("chaine"));
        writer.writeAttribute(QStringLiteral("id"), composite->id());
        writer.writeAttribute(QStringLiteral("titre"), composite->titre());

        if (!composite->description().isEmpty())
            writer.writeTextElement(QStringLiteral("description"), composite->description());

        if (composite->echeance().isValid())
            writer.writeTextElement(QStringLiteral("echeance"), composite->echeance().toString(Qt::ISODate));

        writer.writeTextElement(QStringLiteral("statut"), etatVersChaine(composite->getEtat()));
        ecrirePlanification(writer, composite->planification());

        for (const auto& enfant : composite->enfants())
            if (enfant)
                ecrireElement(writer, enfant.get(), wf);

        ecrireDependancesEntrantes(writer, composite, workflowParent);
        writer.writeEndElement(); // </workflow> ou </chaine>
    }
}

std::unique_ptr<AbstractTache> SerialiseurXml::lireElement(QXmlStreamReader& reader, Workflow* workflowParent, QHash<QString, AbstractTache*>& indexParId, std::vector<DependanceEnAttente>& dependancesEnAttente) const
{
    const QString balise = reader.name().toString();
    const QXmlStreamAttributes attrs = reader.attributes();
    const QString id = attrs.value(QStringLiteral("id")).toString();
    const QString titre = attrs.value(QStringLiteral("titre")).toString();

    std::vector<std::pair<QString, ConditionDependance>> depsLocales;

    // --- Lecture d'une <tache> ---
    if (balise == QLatin1String("tache"))
    {
        QString description;
        QDateTime echeance;
        QString commande;
        qint64 dureePrevue = 60;
        qint64 dureeEcoulee = 0;
        int codeRetour = -1;
        Etat etat = Etat::EN_ATTENTE;
        Ressources ressources;
        bool aPlanification = false;
        Planification planification;
        Journal journal;
        QMap<QString, QString> parametres;

        while (reader.readNextStartElement())
        {
            const QStringView nom = reader.name();
            if (nom == QLatin1String("description"))
                description = reader.readElementText();
            else if (nom == QLatin1String("echeance"))
                echeance = QDateTime::fromString(reader.readElementText().trimmed(), Qt::ISODate);
            else if (nom == QLatin1String("duree")) {
                const qint64 val = reader.readElementText().trimmed().toLongLong();
                if (val > 0)
                    dureePrevue = val;
            }
            else if (nom == QLatin1String("dureeEcoulee"))
                dureeEcoulee = reader.readElementText().trimmed().toLongLong();
            else if (nom == QLatin1String("statut") || nom == QLatin1String("etat"))
                etat = chaineVersEtat(reader.readElementText());
            else if (nom == QLatin1String("commande"))
                commande = reader.readElementText();
            else if (nom == QLatin1String("codeRetour"))
                codeRetour = reader.readElementText().trimmed().toInt();
            else if (nom == QLatin1String("ressources"))
                ressources = lireRessources(reader);
            else if (nom == QLatin1String("planification")) {
                planification = lirePlanification(reader);
                aPlanification = true;
            }
            else if (nom == QLatin1String("journal"))
                lireJournal(reader, journal);
            else if (nom == QLatin1String("parametres"))
            {
                while (reader.readNextStartElement())
                {
                    if (reader.name() == QLatin1String("parametre"))
                    {
                        const QXmlStreamAttributes pAttrs = reader.attributes();
                        const QString cle = pAttrs.value(QStringLiteral("cle")).toString();
                        const QString val = pAttrs.value(QStringLiteral("valeur")).toString();
                        if (!cle.isEmpty())
                            parametres.insert(cle, val);
                    }
                    reader.skipCurrentElement();
                }
            }
            else if (nom == QLatin1String("dependance"))
            {
                const QXmlStreamAttributes dAttrs = reader.attributes();
                const QString srcId = dAttrs.value(QStringLiteral("source")).toString();
                const ConditionDependance cond =
                    chaineVersCondition(dAttrs.value(QStringLiteral("condition")).toString());
                if (!srcId.isEmpty())
                    depsLocales.emplace_back(srcId, cond);
                reader.skipCurrentElement();
            }
            else
                reader.skipCurrentElement();
        }

        auto tache = std::make_unique<Tache>(titre, commande, secondesEnDuree(dureePrevue), description, echeance, id);
        tache->setEtat(etat);
        if (dureeEcoulee > 0)
            tache->avancerExecution(secondesEnDuree(dureeEcoulee));

        tache->setCodeRetour(codeRetour);
        tache->setRessources(ressources);
        if (aPlanification)
            tache->setPlanification(planification);

        for (const EntreeJournal& entree : journal.getEntrees())
            tache->journal().ajouterEntree(entree.message, entree.heure);

        for (auto it = parametres.constBegin(); it != parametres.constEnd(); ++it)
            tache->setParametre(it.key(), it.value());


        if (workflowParent)
            for (const auto& [srcId, cond] : depsLocales)
                dependancesEnAttente.push_back({workflowParent, srcId, tache->id(), cond});

        indexParId.insert(tache->id(), tache.get());
        return tache;
    }

    // --- Lecture d'un <workflow> ou d'une <chaine> ---
    if (balise == QLatin1String("workflow") || balise == QLatin1String("chaine"))
    {
        const bool estWorkflow = (balise == QLatin1String("workflow"));
        std::unique_ptr<TacheComposite> composite;
        Workflow* wfCourant = nullptr;

        if (estWorkflow)
        {
            auto wf = std::make_unique<Workflow>(titre, QString(), QDateTime(), id);
            wfCourant = wf.get();
            composite = std::move(wf);
        }
        else
            composite = std::make_unique<ChaineTaches>(titre, QString(), QDateTime(), id);

        while (reader.readNextStartElement())
        {
            const QStringView nom = reader.name();
            if (nom == QLatin1String("description"))
                composite->setDescription(reader.readElementText());
            else if (nom == QLatin1String("echeance"))
            {
                const QDateTime dt = QDateTime::fromString(reader.readElementText().trimmed(), Qt::ISODate);
                if (dt.isValid())
                    composite->setEcheance(dt);
            }
            else if (nom == QLatin1String("statut") || nom == QLatin1String("etat"))
                composite->setEtat(chaineVersEtat(reader.readElementText()));
            else if (nom == QLatin1String("planification"))
                composite->setPlanification(lirePlanification(reader));
            else if (nom == QLatin1String("dependance"))
            {
                const QXmlStreamAttributes dAttrs = reader.attributes();
                const QString srcId = dAttrs.value(QStringLiteral("source")).toString();
                const QString dstId = dAttrs.value(QStringLiteral("destination")).toString();
                const ConditionDependance cond = chaineVersCondition(dAttrs.value(QStringLiteral("condition")).toString());

                if (wfCourant && !srcId.isEmpty() && !dstId.isEmpty())
                {
                    // Cas où une dépendance est déclarée directement sous <workflow>
                    dependancesEnAttente.push_back({wfCourant, srcId, dstId, cond});
                }
                else if (workflowParent && !srcId.isEmpty())
                {
                    // Cas où ce sous-workflow/chaîne dépend d'un élément dans son workflow parent
                    depsLocales.emplace_back(srcId, cond);
                }
                reader.skipCurrentElement();
            }
            else if (nom == QLatin1String("tache") || nom == QLatin1String("chaine") || nom == QLatin1String("workflow"))
            {
                auto enfant = lireElement(reader, wfCourant, indexParId, dependancesEnAttente);
                if (!enfant)
                    return nullptr;

                composite->ajouterElement(std::move(enfant));
            }
            else
                reader.skipCurrentElement();
        }

        if (workflowParent)
            for (const auto& [srcId, cond] : depsLocales)
                dependancesEnAttente.push_back({workflowParent, srcId, composite->id(), cond});

        indexParId.insert(composite->id(), composite.get());
        return composite;
    }

    // Balise racine/enfant non reconnue
    reader.skipCurrentElement();
    return nullptr;
}
