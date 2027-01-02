# ██╗  ██╗██████╗  ██████╗ ███████╗
# ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
# █████╔╝ ██║  ██║██║   ██║███████╗
# ██╔═██╗ ██║  ██║██║   ██║╚════██║
# ██║  ██╗██████╔╝╚██████╔╝███████║
# ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
# ---------------------------------
#   KD's Homebrew Linux Distro
# ---------------------------------

# The Boxes application. Its module is a library so that the test opens the
# same window the program does.

find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS DBusAddons Kirigami Notifications)
find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Network QuickControls2 Widgets)

qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

remove_definitions(-DTRANSLATION_DOMAIN=\"kcm_kdos_boxes\")
add_definitions(-DTRANSLATION_DOMAIN=\"kdos-boxes\")

# The swatches are the settings page's own, so a colour reads the same in both.
set_source_files_properties(../ui/AccentPicker.qml PROPERTIES QT_RESOURCE_ALIAS qml/AccentPicker.qml)

qt_add_library(kdosboxes STATIC)
qt_add_qml_module(kdosboxes
    URI org.kdos.boxes
    VERSION 1.0
    NO_IMPORT_SCAN
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/org/kdos/boxes
    SOURCES
        boxappsmodel.cpp boxappsmodel.h
        boxesapp.cpp boxesapp.h
        createjob.cpp createjob.h
        newbox.cpp newbox.h
    QML_FILES
        ../ui/AccentPicker.qml
        qml/ApplicationsPane.qml
        qml/BoxPage.qml
        qml/HomePage.qml
        qml/Main.qml
        qml/NewBoxPage.qml
        qml/OverviewPane.qml
        qml/PackagesPane.qml
        qml/ProgressPane.qml
        qml/ReachPane.qml
        qml/SnapshotsPane.qml
        qml/SourcePane.qml
        qml/SummaryPane.qml
        qml/NamePane.qml
)
target_include_directories(kdosboxes PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(kdosboxes PUBLIC kdos_boxes_common Qt6::Network Qt6::Quick KF6::I18nQml)

qt_add_executable(kdos-boxes main.cpp)
target_compile_definitions(kdos-boxes PRIVATE KDOS_BOXES_VERSION="${PROJECT_VERSION}")
target_link_libraries(kdos-boxes PRIVATE kdosboxes kdosboxesplugin Qt6::QuickControls2 Qt6::Widgets KF6::DBusAddons KF6::Notifications)

install(TARGETS kdos-boxes ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES data/io.kdos.boxes.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES data/kdos-boxes.notifyrc DESTINATION ${KDE_INSTALL_KNOTIFYRCDIR})
