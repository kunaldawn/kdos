find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS Test)

include(ECMAddTests)

ecm_add_test(migratetest.cpp ${CMAKE_SOURCE_DIR}/src/advisor.cpp ${CMAKE_SOURCE_DIR}/src/migrator.cpp
    TEST_NAME migratetest
    LINK_LIBRARIES kdosmigrate Qt6::Test
)
target_compile_definitions(migratetest PRIVATE
    FAKE_HELPER="${CMAKE_CURRENT_SOURCE_DIR}/fakehelper.sh"
    DATA_DIR="${CMAKE_SOURCE_DIR}/data")
