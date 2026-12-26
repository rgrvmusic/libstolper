cmake_minimum_required(VERSION 3.15)
project(libStolper VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

option(KAOSSDJ_BUILD_TESTS "Build protocol test programs" ON)
option(KAOSSDJ_BUILD_EXAMPLES "Build example programs" ON)
option(KAOSSDJ_BUILD_BACKEND "Build Linux ALSA rawmidi backend" ON)

install(DIRECTORY include/ DESTINATION include)

if(KAOSSDJ_BUILD_BACKEND)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(ALSA QUIET IMPORTED_TARGET alsa)
    endif()

    if(TARGET PkgConfig::ALSA)
        set(KAOSSDJ_ALSA_TARGET PkgConfig::ALSA)
    else()
        find_path(ALSA_INCLUDE_DIR NAMES alsa/asoundlib.h)
        find_library(ALSA_LIBRARY NAMES asound)
        if(NOT ALSA_INCLUDE_DIR OR NOT ALSA_LIBRARY)
            message(FATAL_ERROR "kaossdj: ALSA not found (install libasound2-dev, or configure with -DKAOSSDJ_BUILD_BACKEND=OFF for the header-only decoder)")
        endif()
        add_library(kaossdj_alsa UNKNOWN IMPORTED)
        set_target_properties(kaossdj_alsa PROPERTIES
            IMPORTED_LOCATION "${ALSA_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${ALSA_INCLUDE_DIR}")
        set(KAOSSDJ_ALSA_TARGET kaossdj_alsa)
    endif()

    add_library(kaossdj STATIC src/kaossdj.c src/kaossdj_audio.c)
    target_include_directories(kaossdj PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(kaossdj PUBLIC ${KAOSSDJ_ALSA_TARGET})

    install(TARGETS kaossdj DESTINATION lib)
endif()

if(KAOSSDJ_BUILD_TESTS)
    add_executable(test_protocol tests/test_protocol.c)
    target_include_directories(test_protocol PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    add_executable(test_audio tests/test_audio.c)
    target_include_directories(test_audio PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
endif()

if(KAOSSDJ_BUILD_EXAMPLES AND TARGET kaossdj)
    add_executable(kaossdj_monitor examples/kaossdj_monitor.c)
    target_link_libraries(kaossdj_monitor PRIVATE kaossdj)
endif()
