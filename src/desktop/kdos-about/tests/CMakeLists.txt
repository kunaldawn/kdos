find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Test)

include(ECMAddTests)

ecm_add_test(abouttest.cpp
    TEST_NAME abouttest
    LINK_LIBRARIES kdosabout kdosaboutplugin Qt6::Test Qt6::QuickControls2 Qt6::Widgets
)
target_compile_definitions(abouttest PRIVATE
    FAKE="${CMAKE_CURRENT_SOURCE_DIR}/fake.sh"
    FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures"
    DATA_DIR="${CMAKE_SOURCE_DIR}/data"
)
set_tests_properties(abouttest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QUICK_CONTROLS_STYLE=org.kde.desktop")
