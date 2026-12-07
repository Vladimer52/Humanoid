if(ESP_PLATFORM)
    project(spine_esp32s3)
    idf_component_register(
        SRCS "src/framing.cpp"
        INCLUDE_DIRS "include"
    )
    idf_build_set_property(CXX_COMPILE_OPTIONS "-std=gnu++23" APPEND)
else()
    add_library(humanoid_common STATIC
        "src/framing.cpp"
    )
    target_include_directories(humanoid_common PUBLIC
        "${CMAKE_CURRENT_LIST_DIR}/include"
    )
    target_compile_features(humanoid_common PUBLIC cxx_std_23)
endif()
