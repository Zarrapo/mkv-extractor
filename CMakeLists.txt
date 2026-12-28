cmake_minimum_required(VERSION 3.16)
project(mkv-extractor VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(mkv-extractor src/main.cpp)
target_link_libraries(mkv-extractor PRIVATE Qt6::Widgets)

install(TARGETS mkv-extractor RUNTIME DESTINATION bin)

option(MKV_EXTRACTOR_BUILD_TESTS "Compilar pruebas de regresión (requiere ffmpeg y MKVToolNix)" OFF)
if(MKV_EXTRACTOR_BUILD_TESTS)
    enable_testing()
    add_executable(mkv-extractor-tests tests/regression.cpp)
    target_link_libraries(mkv-extractor-tests PRIVATE Qt6::Widgets)
    add_test(NAME regression COMMAND mkv-extractor-tests)
    set_tests_properties(regression PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
endif()
