cmake_minimum_required(VERSION 3.22)
project(Pokemon_battle_lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Shared build settings for our targets.
add_library(project_options INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(project_options INTERFACE
        -Wall -Wextra -Wpedantic
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
        $<$<CONFIG:Debug>:-fno-omit-frame-pointer>
    )
    target_link_options(project_options INTERFACE
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
    )
endif()


include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
)
FetchContent_MakeAvailable(json)

FetchContent_Declare(httplib
    URL https://github.com/yhirose/cpp-httplib/archive/refs/tags/v0.68.0.tar.gz
)
FetchContent_MakeAvailable(httplib)


add_library(engine STATIC src/engine/engine.cpp src/engine/battle_factory.cpp)
target_include_directories(engine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(engine PRIVATE project_options)

add_library(battle_api src/api/serialization.cpp)
target_link_libraries(battle_api
    PUBLIC engine nlohmann_json::nlohmann_json
    PRIVATE project_options
)

add_executable(battle_cli src/cli/main.cpp)
target_link_libraries(battle_cli PRIVATE engine battle_api project_options)

add_executable(battle_server src/server/main.cpp)
target_link_libraries(battle_server
    PRIVATE battle_api httplib::httplib project_options
)

include(CTest)
if(BUILD_TESTING)
    include(FetchContent)
    # Use extraction timestamps with newer CMake versions.
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    )
    FetchContent_MakeAvailable(googletest)

    add_executable(engine_tests tests/engine_test.cpp)
    target_link_libraries(engine_tests PRIVATE engine project_options GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(engine_tests)

    add_executable(serialization_tests tests/serialization_test.cpp)

    target_link_libraries(serialization_tests
        PRIVATE battle_api project_options GTest::gtest_main
    )

    gtest_discover_tests(serialization_tests)
endif()
