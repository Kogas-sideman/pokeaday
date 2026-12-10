cmake_minimum_required(VERSION 3.16)
project(PokeADay VERSION 2.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Network Qml Quick QuickControls2 Multimedia)

# The tests are built too, unless you say -DPOKEDEX_TESTS=OFF (the Raspberry Pi setup does, to save time)
option(POKEDEX_TESTS "Build the tests" ON)
if(POKEDEX_TESTS)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test QuickTest)
endif()

# Everything except main() goes in a library, so the tests can use exactly the same code and screens
qt_add_library(pokedex_core STATIC
    src/AppSetup.cpp
    src/AppSetup.h
    src/FileStore.cpp
    src/FileStore.h
    src/Pictures.cpp
    src/Pictures.h
    src/DexData.cpp
    src/DexData.h
    src/PokemonData.h
    src/Regions.cpp
    src/Regions.h
    src/AppSettings.cpp
    src/AppSettings.h
    src/DexList.cpp
    src/DexList.h
    src/DexState.cpp
    src/DexState.h
    src/Tracker.cpp
    src/Tracker.h
    src/CryPlayer.cpp
    src/CryPlayer.h
    src/Deck.cpp
    src/Deck.h
    src/TrainerProfile.cpp
    src/TrainerProfile.h
)
target_include_directories(pokedex_core PUBLIC src)
target_link_libraries(pokedex_core PUBLIC Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Multimedia)

# Every screen, in qml/. "import Pokedex" gets them.
set(QML_FILES
    qml/Main.qml
    qml/Theme.qml
    qml/Icon.qml
    qml/IconButton.qml
    qml/Light.qml
    qml/Countdown.qml
    qml/Header.qml
    qml/PokeButton.qml
    qml/NameBar.qml
    qml/TypeBadge.qml
    qml/Sparkles.qml
    qml/Reveal.qml
    qml/TrainerSprite.qml
    qml/TrainerSprites.qml
    qml/TrainerCard.qml
    qml/ArtPanel.qml
    qml/Footer.qml
    qml/Panel.qml
    qml/PageTabs.qml
    qml/DexPage.qml
    qml/StatsPage.qml
    qml/Stage.qml
    qml/Nothing.qml
    qml/EvoPage.qml
    qml/FormsPage.qml
    qml/SubTabs.qml
    qml/SizeChart.qml
    qml/AnatomyPage.qml
    qml/BiomeScene.qml
    qml/BiomePage.qml
    qml/MorePage.qml
    qml/SearchList.qml
    qml/TrackerView.qml
    qml/OptionChip.qml
    qml/SettingsMenu.qml
)
set_source_files_properties(qml/Theme.qml qml/TrainerSprites.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
foreach(file ${QML_FILES})
    get_filename_component(name ${file} NAME)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name})    # qrc:/Pokedex/Main.qml
endforeach()
qt_add_qml_module(pokedex_core URI Pokedex VERSION 1.0 QML_FILES ${QML_FILES})
# The version at the top of this file, shown in the settings. Change it there for a new release.
target_compile_definitions(pokedex_core PRIVATE POKEDEX_VERSION="${PROJECT_VERSION}")

# The Pokemon data and the font, built into the app
qt_add_resources(pokedex_core data PREFIX / BASE resources FILES
    resources/dex.json
    resources/habitats.json
    resources/fonts/JetBrainsMono-Bold.ttf
    resources/fonts/JetBrainsMono-SemiBold.ttf
    resources/fonts/JetBrainsMono-ExtraBold.ttf
)

set(APP_SOURCES src/main.cpp)
if(WIN32)
    configure_file(app.rc.in app.rc @ONLY)                      # the icon, and the version in Properties
    list(APPEND APP_SOURCES ${CMAKE_CURRENT_BINARY_DIR}/app.rc)
endif()
qt_add_executable(PokeADay WIN32 ${APP_SOURCES})
target_link_libraries(PokeADay PRIVATE pokedex_core pokedex_coreplugin)

# Extra protection that makes bugs harder to abuse
if(MSVC)
    foreach(target PokeADay pokedex_core)
        target_compile_options(${target} PRIVATE /W4 /sdl /guard:cf)
    endforeach()
    target_link_options(PokeADay PRIVATE /guard:cf /DYNAMICBASE /NXCOMPAT)
endif()

if(POKEDEX_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
