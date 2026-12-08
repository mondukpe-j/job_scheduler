cmake_minimum_required(VERSION 3.19)
project(Job_scheduler LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(Job_scheduler
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    Types.h
    ressources.h ressources.cpp
    journal.h journal.cpp
    planification.h planification.cpp
    abstracttache.h abstracttache.cpp
    tache.h tache.cpp
    tachecomposite.h tachecomposite.cpp
    dependance.h dependance.cpp
    chainetaches.h chainetaches.cpp
    workflow.h workflow.cpp
    modeleelements.h modeleelements.cpp
    simulateur.h simulateur.cpp
    iserialiseur.h iserialiseur.cpp


)

target_link_libraries(Job_scheduler
    PRIVATE
        Qt::Core
        Qt::Widgets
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
