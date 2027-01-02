# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   kdos-appimage — the question before an AppImage is installed
# ---------------------------------

cmake_minimum_required(VERSION 3.22)
project(kdos-appimage VERSION 1.0.0 LANGUAGES CXX)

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
find_package(KF6 ${KF_MIN_VERSION} REQUIRED COMPONENTS CoreAddons I18n KIO Kirigami Service)

add_definitions(-DTRANSLATION_DOMAIN=\"kdos-appimage\" -DKDOS_APPIMAGE_VERSION=\"${PROJECT_VERSION}\")

qt_policy(SET QTP0001 NEW)
qt_standard_project_setup(REQUIRES 6.8)

# What the dialog and the thumbnailer share: kdos-appbox's answer about a file,
# and the picture in it.
add_library(kdosappimage STATIC src/appimagefile.cpp src/appimagefile.h)
set_target_properties(kdosappimage PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(kdosappimage PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(kdosappimage PUBLIC Qt6::Core Qt6::Gui)

qt_add_executable(kdos-appimage src/main.cpp)
qt_add_qml_module(kdos-appimage
    URI org.kdos.appimage
    VERSION 1.0
    NO_IMPORT_SCAN
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/org/kdos/appimage
    SOURCES src/installer.cpp src/installer.h
    QML_FILES qml/Main.qml
)
target_link_libraries(kdos-appimage PRIVATE kdosappimage Qt6::Quick Qt6::QuickControls2 Qt6::Widgets KF6::CoreAddons KF6::I18n KF6::I18nQml KF6::KIOGui KF6::Service)

kcoreaddons_add_plugin(kdosappimagethumbnail
    SOURCES src/thumbnailer.cpp src/thumbnailer.h
    INSTALL_NAMESPACE "kf6/thumbcreator"
)
target_link_libraries(kdosappimagethumbnail PRIVATE kdosappimage KF6::CoreAddons KF6::KIOGui)

install(TARGETS kdos-appimage ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES data/io.kdos.appimage.desktop DESTINATION ${KDE_INSTALL_APPDIR})

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
