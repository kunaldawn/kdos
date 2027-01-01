# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   kdos-webapps — a site as an application, over `kdos webapp`
# ---------------------------------

cmake_minimum_required(VERSION 3.22)
project(kdos-webapps VERSION 1.0.0 LANGUAGES CXX)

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

add_definitions(-DTRANSLATION_DOMAIN=\"kdos-webapps\" -DKDOS_WEBAPPS_VERSION=\"${PROJECT_VERSION}\")

qt_policy(SET QTP0001 NEW)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(kdos-webapps src/main.cpp)
qt_add_qml_module(kdos-webapps
    URI org.kdos.webapps
    VERSION 1.0
    NO_IMPORT_SCAN
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/org/kdos/webapps
    SOURCES src/webapps.cpp src/webapps.h
    QML_FILES qml/Main.qml qml/Entry.qml
)
target_include_directories(kdos-webapps PRIVATE src)
target_link_libraries(kdos-webapps PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Widgets KF6::CoreAddons KF6::DBusAddons KF6::I18n KF6::I18nQml KF6::KIOGui KF6::Service)

install(TARGETS kdos-webapps ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES data/io.kdos.webapps.desktop DESTINATION ${KDE_INSTALL_APPDIR})

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
