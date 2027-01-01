# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   kdos-migrate — Move from Windows, and the answer to a Windows program
# ---------------------------------

cmake_minimum_required(VERSION 3.22)
project(kdos-migrate VERSION 1.0.0 LANGUAGES CXX)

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

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Concurrent Core Gui Qml Quick QuickControls2 Widgets)
find_package(KF6 ${KF_MIN_VERSION} REQUIRED COMPONENTS CoreAddons DBusAddons I18n KIO Kirigami Service)

add_definitions(-DTRANSLATION_DOMAIN=\"kdos-migrate\" -DKDOS_MIGRATE_VERSION=\"${PROJECT_VERSION}\")

qt_policy(SET QTP0001 NEW)
qt_standard_project_setup(REQUIRES 6.8)

# The path io.kdos.migrate.policy names; pkexec matches it exactly.
set(KDOS_MIGRATE_HELPER "/usr/libexec/kdos-migrate/kdos-migrate-helper" CACHE STRING "The helper the polkit policy names")

# Everything but the QML modules, whose types each module compiles itself and
# the test compiles again: a type in here would be registered by neither.
add_library(kdosmigrate STATIC
    src/browsers.cpp src/browsers.h
    src/copier.cpp src/copier.h
    src/programs.cpp src/programs.h
    src/volumes.cpp src/volumes.h
    src/windowstree.cpp src/windowstree.h
)
target_include_directories(kdosmigrate PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(kdosmigrate PRIVATE KDOS_MIGRATE_HELPER="${KDOS_MIGRATE_HELPER}")
target_link_libraries(kdosmigrate PUBLIC Qt6::Concurrent Qt6::Core Qt6::Qml KF6::CoreAddons KF6::I18n KF6::KIOGui KF6::Service)

qt_add_executable(kdos-migrate src/migrate-main.cpp)
qt_add_qml_module(kdos-migrate
    URI org.kdos.migrate
    VERSION 1.0
    NO_IMPORT_SCAN
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/org/kdos/migrate
    SOURCES src/migrator.cpp src/migrator.h
    QML_FILES qml/Main.qml qml/VolumePage.qml qml/ItemsPage.qml qml/CopyPage.qml qml/DonePage.qml
)
target_link_libraries(kdos-migrate PRIVATE kdosmigrate Qt6::Quick Qt6::QuickControls2 Qt6::Widgets KF6::DBusAddons KF6::I18nQml)

qt_add_executable(kdos-windows-program src/program-main.cpp)
qt_add_qml_module(kdos-windows-program
    URI org.kdos.windowsprogram
    VERSION 1.0
    NO_IMPORT_SCAN
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/org/kdos/windowsprogram
    SOURCES src/advisor.cpp src/advisor.h
    QML_FILES qml/Program.qml
)
target_link_libraries(kdos-windows-program PRIVATE kdosmigrate Qt6::Quick Qt6::QuickControls2 Qt6::Widgets KF6::I18nQml)

install(TARGETS kdos-migrate kdos-windows-program ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES data/io.kdos.migrate.desktop data/io.kdos.windows-program.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES data/windows-programs.tsv DESTINATION ${KDE_INSTALL_DATADIR}/kdos)
install(FILES helper/io.kdos.migrate.policy DESTINATION ${KDE_INSTALL_DATADIR}/polkit-1/actions)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
