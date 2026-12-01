cmake_minimum_required(VERSION 3.21)

project(Checkers
    VERSION 1.0
    DESCRIPTION "Joc de dames en C++ amb SDL2"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Tots els executables i DLLs al mateix directori: build/<preset>/bin
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# -----------------------------------------------------------------------------
# Dependencies (SDL2, SDL2_image, SDL2_ttf, libpng)
#   bundled : llibreries x86 incloses al repositori (2. Platforms/.../extlibs)
#   vcpkg   : vcpkg les descarrega i compila segons vcpkg.json (x86/x64/ARM64)
# -----------------------------------------------------------------------------
#   system  : Linux/macOS, llibreries del sistema (apt, dnf, pacman, brew...) via pkg-config
set(CHECKERS_DEPS "bundled" CACHE STRING "Origen de les dependencies: bundled, vcpkg o system")
set_property(CACHE CHECKERS_DEPS PROPERTY STRINGS bundled vcpkg system)

set(CHECKERS_WIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/2. Platforms/0. Windows Desktop")
set(CHECKERS_EXTRA_RUNTIME_DLLS "")

if(CHECKERS_DEPS STREQUAL "vcpkg")
    find_package(SDL2 CONFIG REQUIRED)
    find_package(SDL2_image CONFIG REQUIRED)
    find_package(SDL2_ttf CONFIG REQUIRED)
    find_package(PNG REQUIRED)

    set(CHECKERS_SDL_LIBS
        SDL2::SDL2
        $<IF:$<TARGET_EXISTS:SDL2_image::SDL2_image>,SDL2_image::SDL2_image,SDL2_image::SDL2_image-static>
        $<IF:$<TARGET_EXISTS:SDL2_ttf::SDL2_ttf>,SDL2_ttf::SDL2_ttf,SDL2_ttf::SDL2_ttf-static>
        PNG::PNG)

elseif(CHECKERS_DEPS STREQUAL "system")
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2       REQUIRED IMPORTED_TARGET sdl2)
    pkg_check_modules(SDL2_IMAGE REQUIRED IMPORTED_TARGET SDL2_image)
    pkg_check_modules(SDL2_TTF   REQUIRED IMPORTED_TARGET SDL2_ttf)
    pkg_check_modules(LIBPNG     REQUIRED IMPORTED_TARGET libpng)

    set(CHECKERS_SDL_LIBS PkgConfig::SDL2 PkgConfig::SDL2_IMAGE PkgConfig::SDL2_TTF PkgConfig::LIBPNG)

elseif(CHECKERS_DEPS STREQUAL "bundled")
    if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
        message(FATAL_ERROR
            "Les llibreries incloses al repositori nomes son per a Windows x86 (32 bits).\n"
            "Fes servir un preset x86 (p. ex. 'x86-debug') o un preset vcpkg (p. ex. 'x64-vcpkg-debug').")
    endif()

    set(_extlibs "${CHECKERS_WIN_DIR}/extlibs")
    set(_bin "${CHECKERS_WIN_DIR}/Program")

    # Defineix una llibreria importada a partir d'un .lib + .dll inclosos al repo
    function(checkers_import_dll target implib dll)
        add_library(${target} SHARED IMPORTED GLOBAL)
        set_target_properties(${target} PROPERTIES
            IMPORTED_IMPLIB "${_extlibs}/${implib}"
            IMPORTED_LOCATION "${_bin}/${dll}"
            INTERFACE_INCLUDE_DIRECTORIES "${ARGN}")
        foreach(_f "${_extlibs}/${implib}" "${_bin}/${dll}")
            if(NOT EXISTS "${_f}")
                message(FATAL_ERROR "Falta la dependencia: ${_f}\nExecuta check_setup.ps1 -Repair")
            endif()
        endforeach()
    endfunction()

    checkers_import_dll(Checkers::SDL2       SDL2.lib       SDL2.dll       "${_extlibs}/SDL/include")
    checkers_import_dll(Checkers::SDL2_image SDL2_image.lib SDL2_image.dll "${_extlibs}/SDL/include")
    checkers_import_dll(Checkers::SDL2_ttf   SDL2_ttf.lib   SDL2_ttf.dll   "${_extlibs}/SDL_ttf/include")
    checkers_import_dll(Checkers::PNG        libpng16.lib   libpng16.dll   "${_extlibs}/libpng")

    set(CHECKERS_SDL_LIBS Checkers::SDL2 Checkers::SDL2_image Checkers::SDL2_ttf Checkers::PNG)
    # DLLs que carreguen SDL2_image/SDL2_ttf indirectament
    set(CHECKERS_EXTRA_RUNTIME_DLLS "${_bin}/zlib1.dll" "${_bin}/libfreetype-6.dll")
else()
    message(FATAL_ERROR "CHECKERS_DEPS ha de ser 'bundled', 'vcpkg' o 'system' (valor actual: '${CHECKERS_DEPS}')")
endif()

# -----------------------------------------------------------------------------
# Llibreria amb la logica del joc + la llibreria grafica
# -----------------------------------------------------------------------------
set(GRAPHIC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/0. C++ Code/Graphic Lib")
set(LOGIC_DIR   "${CMAKE_CURRENT_SOURCE_DIR}/0. C++ Code/Logic Game")
set(DATA_DIR    "${CMAKE_CURRENT_SOURCE_DIR}/1. Resources/data")

add_library(checkers_core STATIC
    "${GRAPHIC_DIR}/debug.cpp"
    "${GRAPHIC_DIR}/image_png.cpp"
    "${GRAPHIC_DIR}/keyboard.cpp"
    "${GRAPHIC_DIR}/mouse.cpp"
    "${GRAPHIC_DIR}/NFont/NFont.cpp"
    "${GRAPHIC_DIR}/NFont/SDL_FontCache.cpp"
    "${GRAPHIC_DIR}/sound.cpp"
    "${GRAPHIC_DIR}/sprites.cpp"
    "${GRAPHIC_DIR}/stb_vorbis.cpp"
    "${GRAPHIC_DIR}/video.cpp"
    "${LOGIC_DIR}/cuaMoviments.cpp"
    "${LOGIC_DIR}/fitxa.cpp"
    "${LOGIC_DIR}/GraphicManager.cpp"
    "${LOGIC_DIR}/joc.cpp"
    "${LOGIC_DIR}/moviment.cpp"
    "${LOGIC_DIR}/posicio.cpp"
    "${LOGIC_DIR}/tauler.cpp")

target_include_directories(checkers_core PUBLIC "${LOGIC_DIR}" "${GRAPHIC_DIR}")
target_link_libraries(checkers_core PUBLIC ${CHECKERS_SDL_LIBS})

if(MSVC)
    target_compile_definitions(checkers_core PUBLIC _CRT_SECURE_NO_WARNINGS)
    target_compile_options(checkers_core PUBLIC /W3)
endif()

# Copia al directori de l'executable les DLLs i la carpeta data/
function(checkers_deploy target)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different "${DATA_DIR}" "$<TARGET_FILE_DIR:${target}>/data"
        COMMENT "Copiant data/ i DLLs al costat de ${target}"
        VERBATIM)
    if(WIN32)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:${target}> ${CHECKERS_EXTRA_RUNTIME_DLLS} "$<TARGET_FILE_DIR:${target}>"
            COMMAND_EXPAND_LISTS
            VERBATIM)
    endif()
endfunction()

# -----------------------------------------------------------------------------
# Executable del joc
# -----------------------------------------------------------------------------
add_executable(Checkers "${LOGIC_DIR}/main.cpp")
target_link_libraries(Checkers PRIVATE checkers_core)
checkers_deploy(Checkers)

# -----------------------------------------------------------------------------
# Tests (ctest --preset <nom>)
# -----------------------------------------------------------------------------
include(CTest)
if(BUILD_TESTING)
    add_executable(test_tauler tests/test_tauler.cpp)
    target_link_libraries(test_tauler PRIVATE checkers_core)
    checkers_deploy(test_tauler)
    add_test(NAME tauler COMMAND test_tauler WORKING_DIRECTORY $<TARGET_FILE_DIR:test_tauler>)

    add_executable(test_regles tests/test_regles.cpp)
    target_link_libraries(test_regles PRIVATE checkers_core)
    checkers_deploy(test_regles)
    add_test(NAME regles COMMAND test_regles WORKING_DIRECTORY $<TARGET_FILE_DIR:test_regles>)

    add_executable(test_ordinador tests/test_ordinador.cpp)
    target_link_libraries(test_ordinador PRIVATE checkers_core)
    checkers_deploy(test_ordinador)
    add_test(NAME ordinador COMMAND test_ordinador WORKING_DIRECTORY $<TARGET_FILE_DIR:test_ordinador>)
endif()
