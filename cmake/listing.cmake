# Script lancé par la cible "listing" (cmake -P).
# Rassemble tous les .h et .cpp du projet dans un seul fichier texte,
# avec un en-tête avant chaque fichier.
#
# Variables attendues : SOURCE_DIR (racine du projet), SORTIE (fichier produit)

file(GLOB entetes RELATIVE ${SOURCE_DIR} ${SOURCE_DIR}/header/*.h)
file(GLOB sources RELATIVE ${SOURCE_DIR} ${SOURCE_DIR}/src/*.cpp)
list(SORT entetes)
list(SORT sources)

string(TIMESTAMP date "%d/%m/%Y %H:%M")
set(trait "================================================================================")

file(WRITE ${SORTIE} "Listing du code source - Job Scheduler\n")
file(APPEND ${SORTIE} "ASSOGBA Jean-Marie, BARRO Lamine\n")
file(APPEND ${SORTIE} "Généré le ${date}\n\n")

file(APPEND ${SORTIE} "Fichiers :\n")
foreach(f IN LISTS entetes sources)
    file(APPEND ${SORTIE} "  ${f}\n")
endforeach()
file(APPEND ${SORTIE} "\n")

foreach(f IN LISTS entetes sources)
    file(READ ${SOURCE_DIR}/${f} contenu)
    # les en-têtes sont en CRLF : on garde un listing homogène en LF
    string(REPLACE "\r\n" "\n" contenu "${contenu}")
    file(APPEND ${SORTIE} "${trait}\n  ${f}\n${trait}\n\n${contenu}\n\n")
endforeach()

message(STATUS "Listing écrit dans ${SORTIE}")
