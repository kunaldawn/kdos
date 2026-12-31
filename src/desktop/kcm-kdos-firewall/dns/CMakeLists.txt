add_library(kdosdns STATIC dnscontroller.cpp)
set_target_properties(kdosdns PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(kdosdns PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(kdosdns PUBLIC kdosfirewall Qt6::Core Qt6::DBus KF6::I18n)

kcmutils_add_qml_kcm(kcm_kdos_dns SOURCES dnskcm.cpp)
target_link_libraries(kcm_kdos_dns PRIVATE kdosdns KF6::CoreAddons KF6::KCMUtilsQuick Qt6::Qml)
