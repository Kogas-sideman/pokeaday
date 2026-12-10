# The tests. Run them with:  ctest --test-dir <build folder> --output-on-failure
# They need a screen, so on a computer without one set QT_QPA_PLATFORM=offscreen first.

function(pokedex_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE pokedex_core pokedex_coreplugin Qt6::Test Qt6::Qml Qt6::Quick)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

pokedex_test(tst_startup)
pokedex_test(tst_filestore)
pokedex_test(tst_regions)
pokedex_test(tst_settings)
pokedex_test(tst_dexlist)
pokedex_test(tst_dexstate)

# The screen tests: every tst_*.qml file in tests/qml
qt_add_executable(tst_qml tst_qml.cpp)
target_link_libraries(tst_qml PRIVATE pokedex_core pokedex_coreplugin Qt6::QuickTest Qt6::Qml Qt6::Quick)
target_compile_definitions(tst_qml PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml")
add_test(NAME tst_qml COMMAND tst_qml)

# Screenshots, for looking at the screens (not a test, not part of the app)
qt_add_executable(shoot shoot.cpp)
target_link_libraries(shoot PRIVATE pokedex_core pokedex_coreplugin Qt6::Test Qt6::Qml Qt6::Quick)
pokedex_test(tst_cries)
pokedex_test(tst_deck)
pokedex_test(tst_trainerprofile)
pokedex_test(tst_tracker)
