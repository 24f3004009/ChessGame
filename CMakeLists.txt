cmake_minimum_required(VERSION 3.28)
project(ChessGame LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(FetchContent)
set(SFML_BUILD_AUDIO OFF)
set(SFML_BUILD_NETWORK OFF)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.1.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

add_library(chess_rules STATIC
    include/Piece.hpp src/Piece.cpp
    include/Board.hpp src/Board.cpp
    include/Chess.hpp src/Chess.cpp)
target_compile_features(chess_rules PUBLIC cxx_std_17)
target_include_directories(chess_rules PUBLIC include)

add_executable(main src/main.cpp src/Game.cpp include/Game.hpp)
target_compile_features(main PRIVATE cxx_std_17)
target_link_libraries(main PRIVATE chess_rules SFML::Graphics)

# Keep the executable self-contained when launched from an IDE or Explorer.
add_custom_command(TARGET main POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/pieces" "$<TARGET_FILE_DIR:main>/assets/pieces"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${sfml_SOURCE_DIR}/examples/tennis/resources/tuffy.ttf" "$<TARGET_FILE_DIR:main>/assets/tuffy.ttf"
    VERBATIM)

include(CTest)
if(BUILD_TESTING)
    add_executable(chess_tests tests/ChessTests.cpp)
    target_link_libraries(chess_tests PRIVATE chess_rules)
    add_test(NAME chess_rules_test COMMAND chess_tests)
endif()

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT main)
