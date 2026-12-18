# Équivalent qmake du CMakeLists.txt.
# Le projet se compile normalement avec CMake (voir README.md).
# Ce fichier est fourni en plus, pour répondre à la demande d'un .pro.
#
# Utilisation (dans un dossier à part, pour ne pas salir les sources) :
#   mkdir build-qmake && cd build-qmake
#   qmake6 ../job_scheduler.pro
#   make             compile l'application
#   make archive     archive des sources (job_scheduler.tar.gz)
#   make doc         documentation Doxygen (doc/html)
#   make listing     tout le code dans listing.txt

QT += core widgets
CONFIG += c++17 warn_on
TARGET = Job_scheduler

QMAKE_CXXFLAGS += -Wall -Wextra -Wpedantic

INCLUDEPATH += $$PWD/header

HEADERS += \
    header/Types.h \
    header/ressources.h \
    header/journal.h \
    header/planification.h \
    header/abstracttache.h \
    header/tache.h \
    header/tachecomposite.h \
    header/dependance.h \
    header/chainetaches.h \
    header/workflow.h \
    header/modeleelements.h \
    header/simulateur.h \
    header/iserialiseur.h \
    header/serialiseurjson.h \
    header/serialiseurxml.h \
    header/filtretachesproxymodel.h \
    header/mainwindow.h

SOURCES += \
    src/Types.cpp \
    src/ressources.cpp \
    src/journal.cpp \
    src/planification.cpp \
    src/abstracttache.cpp \
    src/tache.cpp \
    src/tachecomposite.cpp \
    src/dependance.cpp \
    src/chainetaches.cpp \
    src/workflow.cpp \
    src/modeleelements.cpp \
    src/simulateur.cpp \
    src/iserialiseur.cpp \
    src/serialiseurjson.cpp \
    src/serialiseurxml.cpp \
    src/filtretachesproxymodel.cpp \
    src/mainwindow.cpp \
    src/main.cpp

FORMS += mainwindow.ui

# make archive : archive des sources (job_scheduler.tar.gz), qui se
# décompresse dans un dossier job_scheduler/
archive.commands = cd $$PWD && tar czf $$OUT_PWD/job_scheduler.tar.gz \
    --transform "s,^,job_scheduler/," \
    CMakeLists.txt job_scheduler.pro Doxyfile mainwindow.ui README.md LICENSE \
    header src docs exemples cmake

# make doc : documentation Doxygen
doc.commands = cd $$PWD && doxygen Doxyfile

# make listing : même script que la cible listing de CMake
listing.commands = cmake -DSOURCE_DIR=$$PWD -DSORTIE=$$OUT_PWD/listing.txt -P $$PWD/cmake/listing.cmake

QMAKE_EXTRA_TARGETS += archive doc listing
