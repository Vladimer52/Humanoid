if(ESP_PLATFORM)
    # Сборка под ESP-IDF (ESP32-S3)
    idf_component_register(
        INCLUDE_DIRS "include"
    )
else()
    # Сборка под стандартный CMake (Orange Pi Brain / Linux unit-tests)
    add_library(humanoid_common INTERFACE)
    target_include_directories(humanoid_common INTERFACE "${CMAKE_CURRENT_LIST_DIR}/include")
endif()
