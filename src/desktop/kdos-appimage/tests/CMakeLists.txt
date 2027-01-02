find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Test)

include(ECMAddTests)

ecm_add_test(appimagetest.cpp ${CMAKE_SOURCE_DIR}/src/installer.cpp ${CMAKE_SOURCE_DIR}/src/thumbnailer.cpp
    TEST_NAME appimagetest
    LINK_LIBRARIES kdosappimage Qt6::Qml Qt6::Test KF6::CoreAddons KF6::I18n KF6::KIOGui KF6::Service
)
target_include_directories(appimagetest PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_definitions(appimagetest PRIVATE FAKE_APPBOX="${CMAKE_CURRENT_SOURCE_DIR}/fakeappbox.sh")
