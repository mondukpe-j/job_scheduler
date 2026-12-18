cmake_minimum_required(VERSION 3.19)
project(Job_scheduler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Avertissements du compilateur (le sujet note la compilation sans warnings)
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

# Le fichier .ui est à la racine du projet
set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_SOURCE_DIR})

# ---------------------------------------------------------------------------
# Bibliothèque du modèle (classes métier, modèle Qt, simulateur, sauvegarde)
# Séparée de l'exécutable pour pouvoir être réutilisée par les tests.
# ---------------------------------------------------------------------------
qt_add_library(job_scheduler_modele STATIC
    header/Types.h           src/Types.cpp
    header/ressources.h      src/ressources.cpp
    header/journal.h         src/journal.cpp
    header/planification.h   src/planification.cpp
    header/abstracttache.h   src/abstracttache.cpp
    header/tache.h           src/tache.cpp
    header/tachecomposite.h  src/tachecomposite.cpp
    header/dependance.h      src/dependance.cpp
    header/chainetaches.h    src/chainetaches.cpp
    header/workflow.h        src/workflow.cpp
    header/modeleelements.h  src/modeleelements.cpp
    header/simulateur.h      src/simulateur.cpp
    header/iserialiseur.h    src/iserialiseur.cpp
    header/serialiseurjson.h src/serialiseurjson.cpp
    header/serialiseurxml.h  src/serialiseurxml.cpp
    header/filtretachesproxymodel.h src/filtretachesproxymodel.cpp
)

target_include_directories(job_scheduler_modele PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/header
)

target_link_libraries(job_scheduler_modele PUBLIC
    Qt::Core
    Qt::Widgets
)

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------
qt_add_executable(Job_scheduler
    WIN32 MACOSX_BUNDLE
    src/main.cpp
    header/mainwindow.h
    src/mainwindow.cpp
    mainwindow.ui
)

target_link_libraries(Job_scheduler PRIVATE
    job_scheduler_modele
)

install(TARGETS Job_scheduler
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET Job_scheduler
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

# ---------------------------------------------------------------------------
# Documentation Doxygen : cmake --build build --target doc
# Génère doc/html à la racine et la copie à côté de l'exécutable,
# où Aide > Documentation (F1) va la chercher.
# ---------------------------------------------------------------------------
find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
    add_custom_target(doc
        COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_CURRENT_SOURCE_DIR}/doc/html
                $<TARGET_FILE_DIR:Job_scheduler>/doc/html
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Génération de la documentation Doxygen"
        VERBATIM
    )
endif()

# ---------------------------------------------------------------------------
# Archive transportable des sources : cmake --build build --target archive
# Produit build/job_scheduler.tar.gz (sans build/ ni doc/), qui se décompresse
# dans un dossier job_scheduler/. Ne dépend pas de git.
# ---------------------------------------------------------------------------
set(DOSSIER_ARCHIVE ${CMAKE_BINARY_DIR}/archive/job_scheduler)
add_custom_target(archive
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${CMAKE_BINARY_DIR}/archive
    COMMAND ${CMAKE_COMMAND} -E make_directory ${DOSSIER_ARCHIVE}
    COMMAND ${CMAKE_COMMAND} -E copy
            CMakeLists.txt job_scheduler.pro Doxyfile mainwindow.ui README.md LICENSE
            ${DOSSIER_ARCHIVE}
    COMMAND ${CMAKE_COMMAND} -E copy_directory header   ${DOSSIER_ARCHIVE}/header
    COMMAND ${CMAKE_COMMAND} -E copy_directory src      ${DOSSIER_ARCHIVE}/src
    COMMAND ${CMAKE_COMMAND} -E copy_directory docs     ${DOSSIER_ARCHIVE}/docs
    COMMAND ${CMAKE_COMMAND} -E copy_directory exemples ${DOSSIER_ARCHIVE}/exemples
    COMMAND ${CMAKE_COMMAND} -E copy_directory cmake    ${DOSSIER_ARCHIVE}/cmake
    COMMAND ${CMAKE_COMMAND} -E chdir ${CMAKE_BINARY_DIR}/archive
            ${CMAKE_COMMAND} -E tar czf ${CMAKE_BINARY_DIR}/job_scheduler.tar.gz job_scheduler
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Création de l'archive job_scheduler.tar.gz"
    VERBATIM
)

# ---------------------------------------------------------------------------
# Listing du code : cmake --build build --target listing
# Rassemble tous les .h et .cpp dans build/listing.txt (script cmake/listing.cmake).
# ---------------------------------------------------------------------------
add_custom_target(listing
    COMMAND ${CMAKE_COMMAND}
            -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}
            -DSORTIE=${CMAKE_BINARY_DIR}/listing.txt
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/listing.cmake
    COMMENT "Génération du listing du code"
    VERBATIM
)
