cmake_minimum_required(VERSION 3.16)
project(PokeADay VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

set(SOURCES
    src/main.cpp
    src/PokedexWidget.cpp
    src/PokedexWidget.h
    src/Pages.cpp
    src/Draw.cpp
    src/Draw.h
    src/DexData.cpp
    src/DexData.h
    src/ImageStore.cpp
    src/ImageStore.h
    src/ShinySparkle.cpp
    src/ShinySparkle.h
    src/GameFilter.cpp
    src/GameFilter.h
    src/DexTracker.cpp
    src/DexTracker.h
    src/PokemonData.h
    resources/resources.qrc         # the Pokemon data and the font, built into the .exe
)
if(WIN32)
    list(APPEND SOURCES app.rc)     # the icon
endif()

add_executable(${PROJECT_NAME} WIN32 ${SOURCES})
target_link_libraries(${PROJECT_NAME} PRIVATE Qt6::Widgets Qt6::Network)

# Extra protection that makes bugs harder to abuse
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /sdl /guard:cf)
    target_link_options(${PROJECT_NAME} PRIVATE /guard:cf /DYNAMICBASE /NXCOMPAT)
endif()
