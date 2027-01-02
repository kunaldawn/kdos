# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   kdos-about — the release, its licences and its credits
# ---------------------------------

cmake_minimum_required(VERSION 3.22)
project(kdos-about VERSION 1.0.0 LANGUAGES CXX)

set(QT_MIN_VERSION "6.10.0")
set(KF_MIN_VERSION "6.22.0")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ECM ${KF_MIN_VERSION} REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(FeatureSummary)

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Widgets)
find_package(KF6 ${KF_MIN_VERSION} REQUIRED COMPONENTS CoreAddons DBusAddons I18n KIO Kirigami Service)

add_definitions(-DTRANSLATION_DOMAIN=\"kdos-about\" -DKDOS_ABOUT_VERSION=\"${PROJECT_VERSION}\")

qt_policy(SET QTP0001 NEW)
qt_standard_project_setup(REQUIRES 6.8)

# The module is a library so that the test opens the same window.
qt_add_library(kdosabout STATIC)
qt_add_qml_module(kdosabout
    URI org.kdos.about
    VERSION 1.0
    NO_IMPORT_SCAN
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/org/kdos/about
    SOURCES src/about.cpp src/about.h src/packagemodel.cpp src/packagemodel.h
    QML_FILES
        qml/Main.qml
        qml/Entry.qml
        qml/OverviewPage.qml
        qml/LicencesPage.qml
        qml/LicencePage.qml
        qml/CreditsPage.qml
)
target_include_directories(kdosabout PUBLIC src)
target_link_libraries(kdosabout PUBLIC Qt6::Quick KF6::CoreAddons KF6::I18n KF6::I18nQml KF6::KIOGui KF6::Service)

qt_add_executable(kdos-about src/main.cpp)
target_link_libraries(kdos-about PRIVATE kdosabout kdosaboutplugin Qt6::QuickControls2 Qt6::Widgets KF6::DBusAddons)

install(TARGETS kdos-about ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES data/io.kdos.about.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES data/credits.tsv DESTINATION ${KDE_INSTALL_DATADIR}/kdos)
# System Settings and Info Center each list the external modules of their own
# directory only.
install(FILES data/kcm_external_kdos_about.desktop DESTINATION ${KDE_INSTALL_DATADIR}/plasma/systemsettings/externalmodules)
install(FILES data/kcm_external_kdos_about.desktop DESTINATION ${KDE_INSTALL_DATADIR}/plasma/kinfocenter/externalmodules)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
