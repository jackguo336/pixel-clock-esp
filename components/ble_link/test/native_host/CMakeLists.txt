# GoogleTest target for the companion session, the advertising packet layout,
# and the message piece helpers. Added by the shared runner at
# test/native_host/; does not load ESP-IDF. Compiles the session against host
# stubs and the companion_protocol codec. The NVS store stays on the Unity
# target; the NimBLE transport and ble_setup have no host suite.
set(BLE_LINK_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set(COMPANION_PROTOCOL_ROOT "${BLE_LINK_ROOT}/../companion_protocol")
set(PLATFORM_ROOT "${BLE_LINK_ROOT}/../platform")
set(SETTINGS_ROOT "${BLE_LINK_ROOT}/../settings")

add_executable(ble_link
    test_inbound_message_pool.cpp
    test_buffered_message_assembler.cpp
    test_outbound_message_splitter.cpp
    test_companion_inbound_message_consumer.cpp
    test_get_device_info_handler.cpp
    test_set_wifi_credentials_handler.cpp
    test_set_time_handler.cpp
    test_display_pair_code_handler.cpp
    test_hide_pair_code_handler.cpp
    test_legacy_advertising.cpp
    test_uuid_text_converter.cpp
    stubs/esp_err.cpp
    "${BLE_LINK_ROOT}/src/inbound_message_pool.cpp"
    "${BLE_LINK_ROOT}/src/buffered_message_assembler.cpp"
    "${BLE_LINK_ROOT}/src/outbound_message_splitter.cpp"
    "${BLE_LINK_ROOT}/src/companion_inbound_message_consumer.cpp"
    "${BLE_LINK_ROOT}/src/companion_message_reply_sender.cpp"
    "${BLE_LINK_ROOT}/src/get_device_info_handler.cpp"
    "${BLE_LINK_ROOT}/src/set_wifi_credentials_handler.cpp"
    "${BLE_LINK_ROOT}/src/set_time_handler.cpp"
    "${BLE_LINK_ROOT}/src/display_pair_code_handler.cpp"
    "${BLE_LINK_ROOT}/src/hide_pair_code_handler.cpp"
    "${BLE_LINK_ROOT}/src/legacy_advertising_packets_builder.cpp"
    "${COMPANION_PROTOCOL_ROOT}/src/message_encoder.cpp"
    "${COMPANION_PROTOCOL_ROOT}/src/message_decoder.cpp"
    "${COMPANION_PROTOCOL_ROOT}/src/get_device_info.cpp"
    "${COMPANION_PROTOCOL_ROOT}/src/set_wifi_credentials.cpp"
    "${COMPANION_PROTOCOL_ROOT}/src/set_time.cpp"
    "${COMPANION_PROTOCOL_ROOT}/src/display_pair_code.cpp"
    "${COMPANION_PROTOCOL_ROOT}/src/hide_pair_code.cpp"
    "${COMPANION_PROTOCOL_ROOT}/src/ack.cpp"
    "${COMPANION_PROTOCOL_ROOT}/src/device_info.cpp"
    "${COMPANION_PROTOCOL_ROOT}/src/rejected.cpp"
)

target_include_directories(ble_link
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/stubs"
        "${BLE_LINK_ROOT}/include"
        "${COMPANION_PROTOCOL_ROOT}/include"
        "${COMPANION_PROTOCOL_ROOT}/src"
        "${PLATFORM_ROOT}/include"
        "${SETTINGS_ROOT}/include"
)

target_compile_options(ble_link
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

target_link_libraries(ble_link
    PRIVATE
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(ble_link TEST_PREFIX "ble_link.")
