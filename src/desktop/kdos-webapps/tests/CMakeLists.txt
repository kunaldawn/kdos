find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Test)

include(ECMAddTests)

ecm_add_test(webappstest.cpp ${CMAKE_SOURCE_DIR}/src/webapps.cpp
    TEST_NAME webappstest
    LINK_LIBRARIES Qt6::Test Qt6::Qml KF6::I18n KF6::KIOGui KF6::Service
)
target_include_directories(webappstest PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_definitions(webappstest PRIVATE FAKE_KDOS="${CMAKE_CURRENT_SOURCE_DIR}/fakekdos.sh")
