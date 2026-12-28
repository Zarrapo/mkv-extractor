cmake_minimum_required(VERSION 3.16)
project(mkv-extractor VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# Commit y fecha que muestra «Acerca de». Sin Git no se anotan
set(commit "")
set(fecha "")
find_program(GIT git)
if(GIT AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
    execute_process(COMMAND "${GIT}" -C "${CMAKE_SOURCE_DIR}" log -1 "--format=%h;%cs"
                    OUTPUT_VARIABLE revision OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE fallo ERROR_QUIET)
    if(NOT fallo)
        list(GET revision 0 commit)
        list(GET revision 1 fecha)
    endif()
    # Un commit nuevo vuelve a configurar al compilar
    if(EXISTS "${CMAKE_SOURCE_DIR}/.git/logs/HEAD")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/.git/logs/HEAD")
    endif()
endif()
add_compile_definitions(APP_VERSION="${PROJECT_VERSION}" APP_COMMIT="${commit}" APP_DATE="${fecha}")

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
