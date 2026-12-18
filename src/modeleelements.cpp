/**
 * @file modeleelements.cpp
 * @brief Implémentation du modèle Qt ModeleElements.
 * @author BARRO Lamine
 */

#include "modeleelements.h"
#include "workflow.h"

// TODO : implémentation

ModeleElements::ModeleElements(QObject *parent) : QAbstractItemModel(parent)
{

}

QModelIndex ModeleElements::index(int row, int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent)) {
        return QModelIndex();
    }

    AbstractTache* enfant = nullptr;

    if (!parent.isValid())
        enfant = m_taches[static_cast<std::size_t>(row)].get();
    else
    {
        auto* parentComposite = dynamic_cast<TacheComposite*>(elementDepuisIndex(parent));
        if (!parentComposite)
            return QModelIndex();

        enfant = parentComposite->enfantAt(row);
    }

    if (!enfant)
        return QModelIndex();

    return createIndex(row, column, enfant);
}

QModelIndex ModeleElements::parent(const QModelIndex &child) const
{
    // internalPointer() contient l'élément lui-même (voir index()) : on remonte à son parent
    auto* element = static_cast<AbstractTache*>(child.internalPointer());
    if (!element)
        return QModelIndex();

    TacheComposite* parentComposite = element->parent();
    if (!parentComposite)
        return QModelIndex(); // élément racine : pas de parent

    return indexDepuisElement(parentComposite, 0); // par convention, le parent est en colonne 0
}

QVariant ModeleElements::data(const QModelIndex& index, int role) const {
    AbstractTache* element = elementDepuisIndex(index);
    if (!element)
        return QVariant();

    if (role == RoleEtatBrut)
        return QVariant::fromValue(element->getEtat());
    if (role == RoleEstEnRetard)
        return element->estEnRetard();
    if (role == RolePointeurElement)
        return QVariant::fromValue(static_cast<void*>(element));

    if (role == Qt::DisplayRole)
        switch (index.column())
        {
        case ColTitre:
            return element->titre();
        case ColType:
            return element->typeElement();
        case ColEtat:
            return etatVersChaine(element->getEtat());
        case ColProgression:
            return QString("%1 %").arg(element->getProgression(), 0, 'f', 0);
        case ColEcheance:
            return element->echeance().toString("dd/MM/yyyy HH:mm");
        default:
            return QVariant();
        }

    return QVariant();
}

bool ModeleElements::setData(const QModelIndex &index, const QVariant &value, int role)
{

    if (!index.isValid() || role != Qt::EditRole) {
        return false;
    }

    AbstractTache* element = elementDepuisIndex(index);
    if (!element) {
        return false;
    }

    switch (index.column())
    {
    case ColTitre:
    {
        const QString nouveauTitre = value.toString().trimmed();
        if (nouveauTitre.isEmpty() || nouveauTitre == element->titre())
            return false;

        if (titreExisteDeja(nouveauTitre, element))
        {
            emit titreRefuse(tr("Le titre « %1 » est déjà utilisé par un autre élément.").arg(nouveauTitre));
            return false;
        }

        element->setTitre(nouveauTitre);
        emit dataChanged(index, index, {Qt::DisplayRole, Qt::EditRole});
        break;
    }
    case ColEtat:
    {
        Etat nouvelEtat;
        if (value.typeId() == qMetaTypeId<Etat>())
        {
            // Cas d'un délégué QComboBox renvoyant directement l'enum
            nouvelEtat = value.value<Etat>();
        }
        else
        {
            // Cas d'une édition par texte (ex. "En cours")
            nouvelEtat = chaineVersEtat(value.toString());
        }

        if (nouvelEtat == element->getEtat())
            return false;

        element->setEtat(nouvelEtat);
        // Un changement d'état peut impacter la progression et les parents composites
        notifierModification(element);
        break;
    }
    case ColEcheance:
    {
        QDateTime nouvelleEcheance;
        if (value.typeId() == QMetaType::QDateTime)
            nouvelleEcheance = value.toDateTime();
        else
            nouvelleEcheance = QDateTime::fromString(value.toString().trimmed(), "dd/MM/yyyy HH:mm");

        if (!nouvelleEcheance.isValid() || nouvelleEcheance == element->echeance())
            return false;

        element->setEcheance(nouvelleEcheance);
        emit dataChanged(index, index, {Qt::DisplayRole, Qt::EditRole, RoleEstEnRetard});
        break;
    }
    case ColType:
    case ColProgression:
    default:
    {
        // Colonnes calculées ou structurelles : non éditables
        return false;
    }
    }

    emit modeleModifie();
    return true;
}

Qt::ItemFlags ModeleElements::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;

    Qt::ItemFlags drapeaux = QAbstractItemModel::flags(index);

    // Seuls le titre, l'état et l'échéance sont modifiables en place
    if (index.column() == ColTitre || index.column() == ColEtat || index.column() == ColEcheance)
        drapeaux |= Qt::ItemIsEditable;

    return drapeaux;
}

QVariant ModeleElements::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal)
        return QVariant();

    if (role == Qt::DisplayRole)
        switch (section)
        {
        case ColTitre:
            return tr("Titre");
        case ColType:
            return tr("Type");
        case ColEtat:
            return tr("État");
        case ColProgression:
            return tr("Progression");
        case ColEcheance:
            return tr("Échéance");
        default:
            return QVariant();
        }

    if (role == Qt::TextAlignmentRole && (section == ColProgression || section == ColEtat))
        return Qt::AlignCenter;

    return QVariant();
}

int ModeleElements::rowCount(const QModelIndex& parent) const {
    if (parent.column() > 0)
        return 0;

    if (!parent.isValid())
        return static_cast<int>(m_taches.size());

    const auto* composite = dynamic_cast<const TacheComposite*>(elementDepuisIndex(parent));
    return composite ? composite->nombreEnfants() : 0;
}

int ModeleElements::columnCount(const QModelIndex& parent) const {
    Q_UNUSED(parent);
    return NbColonnes;
}

bool ModeleElements::ajouterTache(std::unique_ptr<AbstractTache> element, const QModelIndex &parentIndex)
{
    if (!element)
        return false;

    if (!parentIndex.isValid())
    {
        const int nouvelleLigne = static_cast<int>(m_taches.size());

        beginInsertRows(QModelIndex(), nouvelleLigne, nouvelleLigne);
        element->setParent(nullptr);
        m_taches.push_back(std::move(element));
        endInsertRows();

        emit modeleModifie();
        return true;
    }

    // Insertion dans une TacheComposite (Chaîne ou Workflow)
    auto* composite = dynamic_cast<TacheComposite*>(elementDepuisIndex(parentIndex));
    if (!composite)
        return false;

    // Toujours utiliser la colonne 0 du parent pour beginInsertRows()
    const QModelIndex parentCol0 = indexDepuisElement(composite, 0);
    const int nouvelleLigne = composite->nombreEnfants();

    beginInsertRows(parentCol0, nouvelleLigne, nouvelleLigne);
    composite->ajouterElement(std::move(element));
    endInsertRows();

    notifierModification(composite); // Recalcule la progression du conteneur parent
    emit modeleModifie();
    return true;
}

bool ModeleElements::supprimerTache(const QString& id)
{
    AbstractTache* cible = trouverParId(id);
    if (!cible)
        return false;

    QModelIndex indexCible = indexDepuisElement(cible);
    QModelIndex indexParent = indexCible.parent();
    const int ligne = indexCible.row();

    // 1. Prévenir Qt AVANT la destruction du unique_ptr
    beginRemoveRows(indexParent, ligne, ligne);

    // 2. Détruire réellement l'objet (et nettoyer les dépendances si Workflow)
    if (TacheComposite* parentComposite = cible->parent())
        parentComposite->supprimerElement(cible);
    else
        m_taches.erase(m_taches.begin() + ligne);

    // 3. Confirmer à Qt que le conteneur est à jour
    endRemoveRows();

    emit modeleModifie();
    return true;
}

AbstractTache *ModeleElements::elementDepuisIndex(const QModelIndex &index) const
{
    if (index.isValid())
        return static_cast<AbstractTache*>(index.internalPointer());

    return nullptr;
}

QModelIndex ModeleElements::indexDepuisElement(const AbstractTache *element, int colonne) const
{
    if (!element || colonne < 0 || colonne >= NbColonnes)
        return QModelIndex();

    int ligne = -1;

    if (const TacheComposite* parentComposite = element->parent()) {
        // Cas 1 : l'élément est un enfant d'une Chaîne ou d'un Workflow
        ligne = parentComposite->indexDeEnfant(element);
    }
    else
    {
        // Cas 2 : l'élément est une racine stockée dans m_taches
        auto it = std::find_if(m_taches.begin(), m_taches.end(),
                               [element](const std::unique_ptr<AbstractTache>& t) {
                                   return t.get() == element;
                               });
        if (it != m_taches.end())
            ligne = static_cast<int>(std::distance(m_taches.begin(), it));
    }

    if (ligne < 0)
        return QModelIndex(); // Sécurité : élément absent du modèle

    return createIndex(ligne, colonne, element);
}

AbstractTache *ModeleElements::trouverParId(const QString &id) const
{
    if (id.isEmpty()) {
        return nullptr;
    }

    for (const auto& racine : m_taches)
        if (AbstractTache* trouve = trouverParIdRecursif(racine.get(), id))
            return trouve; // Arrêt immédiat dès que l'élément est trouvé

    return nullptr;
}

const std::vector<std::unique_ptr<AbstractTache>> &ModeleElements::racines() const
{
    return m_taches;
}

void ModeleElements::notifierModification(const AbstractTache *element)
{
    if (!element)
        return;

    // 1. Notifier l'élément modifié sur toute sa ligne (toutes les colonnes)
    const QModelIndex debut = indexDepuisElement(element, 0);
    const QModelIndex fin = indexDepuisElement(element, NbColonnes - 1);

    if (!debut.isValid() || !fin.isValid())
    {
        // L'élément n'appartient pas (ou plus) au modèle
        return;
    }

    emit dataChanged(debut, fin, {Qt::DisplayRole, Qt::EditRole, RoleEtatBrut, RoleProgressionBrute, RoleEstEnRetard});

    // 2. Remonter vers chaque parent composite (Chaîne / Workflow) :
    //    la progression et éventuellement l'état des parents dépendent de leurs enfants
    const AbstractTache* parentCourant = element->parent();
    while (parentCourant)
    {
        const QModelIndex idxEtat = indexDepuisElement(parentCourant, ColEtat);
        const QModelIndex idxProgression = indexDepuisElement(parentCourant, ColProgression);

        if (idxEtat.isValid() && idxProgression.isValid())
            emit dataChanged(idxEtat, idxProgression, { Qt::DisplayRole, RoleEtatBrut, RoleProgressionBrute});

        parentCourant = parentCourant->parent();
    }
}

AbstractTache* ModeleElements::trouverParIdRecursif(AbstractTache* courant, const QString& id) const
{
    if (!courant)
        return nullptr;

    if (courant->id() == id)
        return courant;

    // Si le nœud est un conteneur (Chaîne ou Workflow), on explore ses enfants
    if (auto* composite = dynamic_cast<TacheComposite*>(courant))
        for (const auto& enfant : composite->enfants())
            if (AbstractTache* trouve = trouverParIdRecursif(enfant.get(), id))
                return trouve;

    return nullptr;
}

QList<AbstractTache*> ModeleElements::rechercher(const QString& titre) const
{
    QList<AbstractTache*> resultats;
    if (titre.isEmpty())
        return resultats;

    for (const auto& racine : m_taches)
        rechercherRecursif(racine.get(), titre, resultats);

    return resultats;
}

void ModeleElements::rechercherRecursif(AbstractTache* courant, const QString& titre, QList<AbstractTache*>& resultats) const
{
    if (!courant)
        return;

    if (courant->titre().contains(titre, Qt::CaseInsensitive))
        resultats.append(courant);

    // Contrairement à trouverParId, on continue toujours la descente :
    // un enfant peut aussi correspondre au titre recherché.
    if (auto* composite = dynamic_cast<TacheComposite*>(courant))
        for (const auto& enfant : composite->enfants())
            rechercherRecursif(enfant.get(), titre, resultats);
}

bool ModeleElements::contientCycle() const
{
    for (const auto& racine : m_taches)
        if (contientCycleRecursif(racine.get()))
            return true;

    return false;
}

bool ModeleElements::enregistrer(const QString& cheminFichier, const ISerialiseur& serialiseur) const
{
    if (cheminFichier.isEmpty())
        return false;

    return serialiseur.sauvegarder(*this, cheminFichier);
}

bool ModeleElements::charger(const QString& cheminFichier, const ISerialiseur& serialiseur)
{
    if (cheminFichier.isEmpty())
        return false;

    // 1. Chargement dans un modèle temporaire pour ne pas corrompre le modèle courant en cas d'échec
    ModeleElements modeleTemporaire;
    if (!serialiseur.charger(modeleTemporaire, cheminFichier))
        return false;

    // 2. Vérification de cohérence avant d'accepter les données chargées
    if (modeleTemporaire.contientCycle())
    {
        emit cycleDetecte(tr("Chargement annulé : un cycle de dépendances a été détecté dans le fichier."));
        return false;
    }

    // 3. Remplacement atomique des données avec synchronisation propre des vues Qt
    beginResetModel();
    m_taches = std::move(modeleTemporaire.m_taches);
    endResetModel();

    emit modeleModifie();
    return true;
}

void ModeleElements::vider() {
    if (m_taches.empty())
        return;

    beginResetModel();
    m_taches.clear();
    endResetModel();

    emit modeleModifie();
}

bool ModeleElements::contientCycleRecursif(const AbstractTache *courant) const {
    if (!courant)
        return false;

    if (const auto* workflow = dynamic_cast<const Workflow*>(courant))
        if (workflow->contientCycle())
            return true;

    if (const auto* composite = dynamic_cast<const TacheComposite*>(courant))
        for (const auto& enfant : composite->enfants())
            if (contientCycleRecursif(enfant.get()))
                return true;

    return false;
}

bool ModeleElements::titreExisteDeja(const QString& titre, const AbstractTache* elementExclu) const {
    const QString titreNettoye = titre.trimmed();
    if (titreNettoye.isEmpty())
        return false;

    for (const auto& racine : m_taches)
        if (titreExisteDejaRecursif(racine.get(), titreNettoye, elementExclu))
            return true;

    return false;
}

bool ModeleElements::titreExisteDejaRecursif(const AbstractTache* courant, const QString& titreNettoye, const AbstractTache* elementExclu) const
{
    if (!courant)
        return false;

    // On ignore l'élément lui-même (permet par ex. de corriger la casse "tâche 1" -> "Tâche 1")
    if (courant != elementExclu && courant->titre().trimmed().compare(titreNettoye, Qt::CaseInsensitive) == 0)
        return true;

    if (const auto* composite = dynamic_cast<const TacheComposite*>(courant))
        for (const auto& enfant : composite->enfants())
            if (titreExisteDejaRecursif(enfant.get(), titreNettoye, elementExclu))
                return true;

    return false;
}
