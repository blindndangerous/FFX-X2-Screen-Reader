@echo off
setlocal
if defined FFX_TEST_NO_DIALOGS goto run
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0run_without_dialogs.ps1" "%~f0" %*
exit /b %errorlevel%
:run
rem The suite starts the executables it just built by bare name from the working
rem directory. Hardened shells set this variable, which stops that lookup.
set "NoDefaultCurrentDirectoryInExePath="
set "TEST_SRC=%~dp0"
set FFX2_TEXT_SOURCES="%TEST_SRC%..\ffx2_text.cpp" "%TEST_SRC%..\game_text.cpp"
set "REPO_ROOT=%~dp0..\..\.."
call "%REPO_ROOT%\tools\env.bat"
if errorlevel 1 exit /b 1
call "%REPO_ROOT%\Docs\Scripts\evidence_root.bat"
if errorlevel 1 exit /b 1
if /I "%~1"=="--sdl-owner" goto sdlowner
if not defined VCVARSALL exit /b 1
call "%VCVARSALL%" x86 >nul
if not "%errorlevel%"=="0" exit /b 1
if not exist "%REPO_ROOT%\install\sdl3-x86\SDL3.lib" call "%TEST_SRC%..\build_sdl3.bat"
if not exist "%REPO_ROOT%\install\sdl3-x86\SDL3.lib" (
    echo ERROR: SDL3 build failed; see the output above.
    exit /b 1
)
if not defined TEST_BUILD set "TEST_BUILD=%FFX_EVIDENCE_ROOT%\test-build"
set "PYTHONDONTWRITEBYTECODE=1"
if not exist "%TEST_BUILD%" mkdir "%TEST_BUILD%"
pushd "%TEST_BUILD%"
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /Fe:fixture_runtime_test.exe "%TEST_SRC%fixture_runtime_test.cpp"
if errorlevel 1 goto failed
fixture_runtime_test.exe
if errorlevel 1 goto failed
if /I "%~1"=="--fixture-runtime" goto success
if /I "%~1"=="--review" goto review
if /I "%~1"=="--message-hints" goto messagehints
if /I "%~1"=="--puzzle-sequences" goto puzzlesequences
if /I "%~1"=="--abi" goto abi
if /I "%~1"=="--threading" goto threading
if /I "%~1"=="--tail" goto tail
if /I "%~1"=="--overflow" goto overflow
if /I "%~1"=="--hook-batch" goto hookbatch
if /I "%~1"=="--native-actions" goto nativeactions
if /I "%~1"=="--retirement" goto retirement
if /I "%~1"=="--jecht" goto jecht
if /I "%~1"=="--lightning" goto lightning
if /I "%~1"=="--console" goto console
if /I "%~1"=="--dev-pipe" goto devpipe
if /I "%~1"=="--djose-scene" goto djosescene
if /I "%~1"=="--snapshots" goto snapshots
if /I "%~1"=="--readers" goto readers
if /I "%~1"=="--sphere" goto sphere
if /I "%~1"=="--controller" goto controller
if /I "%~1"=="--input-adapter" goto inputadapter
if /I "%~1"=="--warp-flag" goto warpflag
if /I "%~1"=="--input" goto input
if /I "%~1"=="--from-input" goto input
if /I "%~1"=="--movie" goto movie
if /I "%~1"=="--dialogue" goto dialogue
if /I "%~1"=="--butterflies" goto butterflies
if /I "%~1"=="--minigames" goto minigames
if /I "%~1"=="--minigame-completion" goto minigamecompletion
if /I "%~1"=="--navigation-service" goto navigationservice
if /I "%~1"=="--navigation-audio" goto navigationaudio
if /I "%~1"=="--navigation-cues" goto navigationcues
if /I "%~1"=="--navigation-observations" goto navigationcues
if /I "%~1"=="--navigation-geometry" goto navigationgeometry
if /I "%~1"=="--sin-routes" goto sinroutes
if /I "%~1"=="--sin-later-maps" goto sinlatermaps
if /I "%~1"=="--sin-collection" goto sincollection
if /I "%~1"=="--settings-defaults" goto settingsdefaults
if /I "%~1"=="--utilities" goto utilities
if /I "%~1"=="--pedestal" goto pedestal
if /I "%~1"=="--reachability" goto reachability
if /I "%~1"=="--profile" goto profile
if /I "%~1"=="--ffx2-navigation" goto ffx2navigation
if /I "%~1"=="--ffx2-text" goto ffx2text
if /I "%~1"=="--ffx2-field-text" goto ffx2fieldtext
if /I "%~1"=="--ffx2-config" goto ffx2config
if /I "%~1"=="--ffx2-lists" goto ffx2lists
if /I "%~1"=="--ffx2-shop" goto ffx2shop
if /I "%~1"=="--ffx2-battle" goto ffx2battle
if /I "%~1"=="--ffx2-save" goto ffx2save
if /I "%~1"=="--startup" goto startup
if /I "%~1"=="--accessibility" goto accessibility
if /I "%~1"=="--speech" goto speech
if /I "%~1"=="--menu-speech" goto menuspeech
if /I "%~1"=="--atel-resources" goto atelresources

python "%REPO_ROOT%\src\puzzles\tests\test_header_output.py"
if not "%errorlevel%"=="0" goto failed
echo PASS: puzzle generator overwrite protection

:modtoggle
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /Fe:mod_toggle_fixture.exe "%TEST_SRC%mod_toggle_fixture.cpp" "%TEST_SRC%..\mod_toggle.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
mod_toggle_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /WX /EHsc /Gy /std:c++17 /MT /I"%MINHOOK_ROOT%\include" /Fe:mod_resume_fixture.exe "%TEST_SRC%mod_resume_fixture.cpp" "%TEST_SRC%..\mod_toggle.cpp" "%TEST_SRC%..\navigation_observations.cpp" "%TEST_SRC%..\ffx2_title_reader.cpp" /link /OPT:REF user32.lib
if not "%errorlevel%"=="0" goto failed
mod_resume_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--mod-toggle" goto success
:menuspeech
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_READER_TEST /Fe:menu_speech_fixture.exe "%TEST_SRC%menu_speech_fixture.cpp" "%TEST_SRC%..\battle_lists.cpp" "%TEST_SRC%..\field_menus.cpp" "%TEST_SRC%..\system_menus.cpp" "%TEST_SRC%..\text_plan.cpp" "%TEST_SRC%..\ready_game_text.cpp" "%TEST_SRC%..\system_menu_capture.cpp" "%TEST_SRC%..\selection_details.cpp" "%TEST_SRC%..\ready_text.cpp" "%TEST_SRC%..\text.cpp" "%TEST_SRC%..\game_text.cpp" "%TEST_SRC%..\game_text_readers.cpp" "%TEST_SRC%..\settings.cpp" "%TEST_SRC%..\owned_retirement.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
menu_speech_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--menu-speech" goto success
cl /nologo /W4 /EHsc /std:c++17 /MT /Fe:log_history_fixture.exe "%TEST_SRC%log_history_fixture.cpp" "%TEST_SRC%..\log_history.cpp"
if not "%errorlevel%"=="0" goto failed
log_history_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--logs" goto success
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /Fe:puzzle_guide_progress_fixture.exe "%TEST_SRC%puzzle_guide_progress_fixture.cpp"
if not "%errorlevel%"=="0" goto failed
puzzle_guide_progress_fixture.exe
if not "%errorlevel%"=="0" goto failed
:messagehints
cl /nologo /W4 /EHsc /std:c++17 /MT /Fe:puzzle_guide_message_fixture.exe "%TEST_SRC%puzzle_guide_message_fixture.cpp" "%TEST_SRC%..\puzzle_guide_owned.cpp" "%TEST_SRC%..\bevelle_rail_plan.cpp"
if not "%errorlevel%"=="0" goto failed
puzzle_guide_message_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /EHsc /std:c++17 /MT /Fe:zanarkand_guide_fixture.exe "%TEST_SRC%zanarkand_guide_fixture.cpp" "%TEST_SRC%..\puzzle_guide_owned.cpp" "%TEST_SRC%..\bevelle_rail_plan.cpp" "%TEST_SRC%..\nav_geometry.cpp"
if not "%errorlevel%"=="0" goto failed
zanarkand_guide_fixture.exe
if not "%errorlevel%"=="0" goto failed
:puzzlesequences
cl /nologo /W4 /O2 /EHsc /Gy /std:c++17 /MT /Fe:puzzle_sequence_fixture.exe "%TEST_SRC%puzzle_sequence_fixture.cpp" "%TEST_SRC%..\puzzle_guide_owned.cpp" "%TEST_SRC%..\bevelle_rail_plan.cpp" "%TEST_SRC%..\navigation_scene.cpp" "%TEST_SRC%..\nav_interactions.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp" "%TEST_SRC%..\pedestal_rules.cpp" /link /OPT:REF
if not "%errorlevel%"=="0" goto failed
puzzle_sequence_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--puzzle-sequences" goto success
if /I "%~1"=="--message-hints" goto success
:djosescene
rem Development tooling: synthetic Djose scene (gap jump, central lift) and scene snapshot round trip.
cl /nologo /W4 /O2 /EHsc /Gy /std:c++17 /MT /DFFX_DEV_UTILITIES /Fe:djose_scene_fixture.exe "%TEST_SRC%djose_scene_fixture.cpp" "%TEST_SRC%..\puzzle_guide_owned.cpp" "%TEST_SRC%..\bevelle_rail_plan.cpp" "%TEST_SRC%..\navigation_scene.cpp" "%TEST_SRC%..\nav_interactions.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp" "%TEST_SRC%..\pedestal_rules.cpp" /link /OPT:REF
if not "%errorlevel%"=="0" goto failed
djose_scene_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--djose-scene" goto success
goto speech
:snapshots
rem Opt-in: load every %FFX_EVIDENCE_ROOT%\scenes\*.ffxscene written by "scene dump <name>". No file fails.
cl /nologo /W4 /O2 /EHsc /Gy /std:c++17 /MT /DFFX_DEV_UTILITIES /Fe:djose_scene_fixture.exe "%TEST_SRC%djose_scene_fixture.cpp" "%TEST_SRC%..\puzzle_guide_owned.cpp" "%TEST_SRC%..\bevelle_rail_plan.cpp" "%TEST_SRC%..\navigation_scene.cpp" "%TEST_SRC%..\nav_interactions.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp" "%TEST_SRC%..\pedestal_rules.cpp" /link /OPT:REF
if not "%errorlevel%"=="0" goto failed
djose_scene_fixture.exe --snapshots
if not "%errorlevel%"=="0" goto failed
goto success
:speech
if not exist PrismRuntime mkdir PrismRuntime
cl /nologo /W4 /EHsc /std:c++17 /MT /LD /Fe:PrismRuntime\prism.dll "%TEST_SRC%fake_prism.cpp" /link /DEF:"%TEST_SRC%fake_prism.def"
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /EHsc /std:c++17 /MT /DFFX_SPEECH_WAKE_TEST /Fe:runtime_tests.exe "%TEST_SRC%runtime_tests.cpp" "%TEST_SRC%..\mod_toggle.cpp" "%TEST_SRC%..\prism_backend.cpp" "%TEST_SRC%..\speech.cpp" "%TEST_SRC%..\log_capture.cpp" "%TEST_SRC%..\speech_capture.cpp" "%TEST_SRC%..\speech_queue.cpp" "%TEST_SRC%..\speech_domains.cpp" "%TEST_SRC%..\log_history.cpp" "%TEST_SRC%..\text.cpp" "%TEST_SRC%..\settings.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
runtime_tests.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /EHsc /std:c++17 /MT /Fe:prism_adapter_fixture.exe "%TEST_SRC%prism_adapter_fixture.cpp" "%TEST_SRC%..\prism_backend.cpp"
if not "%errorlevel%"=="0" goto failed
prism_adapter_fixture.exe .
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--speech" goto success
:dialogue
cl /nologo /W4 /EHa /std:c++17 /MT /Fe:dialogue_voice_fixture.exe "%TEST_SRC%dialogue_voice_fixture.cpp" "%TEST_SRC%..\dialogue_voice.cpp" "%TEST_SRC%..\movie_dialogue.cpp" "%TEST_SRC%..\messages.cpp" "%TEST_SRC%..\message_text.cpp" "%TEST_SRC%..\text_plan.cpp" "%TEST_SRC%..\settings.cpp" /DFFX_READER_TEST "%TEST_SRC%..\owned_retirement.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
dialogue_voice_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--dialogue" goto success
:movie
cl /nologo /W4 /EHa /std:c++17 /MT /Fe:movie_dialogue_fixture.exe "%TEST_SRC%movie_dialogue_fixture.cpp" "%TEST_SRC%..\movie_dialogue.cpp" "%TEST_SRC%..\settings.cpp" /DFFX_READER_TEST /link user32.lib
if not "%errorlevel%"=="0" goto failed
movie_dialogue_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--movie" goto success
cl /nologo /W4 /EHsc /std:c++17 /MT /Fe:profile_guard.exe "%TEST_SRC%profile_guard.cpp" "%TEST_SRC%..\profile.cpp" /link advapi32.lib
if not "%errorlevel%"=="0" goto failed
profile_guard.exe
if not "%errorlevel%"=="0" goto failed
:ffx2text
cl /nologo /Gy /W4 /EHsc /std:c++17 /MT /Fe:ffx2_text_fixture.exe "%TEST_SRC%ffx2_text_fixture.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if not "%errorlevel%"=="0" goto failed
ffx2_text_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /Gy /W4 /EHsc /std:c++17 /MT /Fe:ffx2_top_menu_fixture.exe "%TEST_SRC%ffx2_top_menu_fixture.cpp" "%TEST_SRC%..\ffx2_top_menu.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if not "%errorlevel%"=="0" goto failed
ffx2_top_menu_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /Fe:ffx2_menu_reader_fixture.exe "%TEST_SRC%ffx2_menu_reader_fixture.cpp" "%TEST_SRC%..\ffx2_menu_reader.cpp" "%TEST_SRC%..\ffx2_top_menu.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_config.cpp" "%TEST_SRC%..\settings.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF user32.lib
if not "%errorlevel%"=="0" goto failed
.\ffx2_menu_reader_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /DFFX2_SUPPORT=1 /DFFX2_EXPERIMENTAL_LISTS=1 /Fe:ffx2_party_menu_fixture.exe "%TEST_SRC%ffx2_menu_reader_fixture.cpp" "%TEST_SRC%..\ffx2_menu_reader.cpp" "%TEST_SRC%..\ffx2_top_menu.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_config.cpp" "%TEST_SRC%..\settings.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF user32.lib
if not "%errorlevel%"=="0" goto failed
.\ffx2_party_menu_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /WX /EHa /std:c++17 /MT /Fe:ffx2_title_off_fixture.exe "%TEST_SRC%ffx2_title_reader_fixture.cpp"
if not "%errorlevel%"=="0" goto failed
.\ffx2_title_off_fixture.exe disabled
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /WX /EHa /std:c++17 /MT /DFFX2_SUPPORT=1 /Fe:ffx2_title_reader_fixture.exe "%TEST_SRC%ffx2_title_reader_fixture.cpp"
if not "%errorlevel%"=="0" goto failed
.\ffx2_title_reader_fixture.exe
if not "%errorlevel%"=="0" goto failed
for %%I in (image writer dispatcher operand) do (
    .\ffx2_title_reader_fixture.exe %%I
    if errorlevel 1 goto failed
)
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /Fe:ffx2_submenus_fixture.exe "%TEST_SRC%ffx2_submenus_fixture.cpp" "%TEST_SRC%..\ffx2_submenus.cpp"
if not "%errorlevel%"=="0" goto failed
.\ffx2_submenus_fixture.exe
if not "%errorlevel%"=="0" goto failed
:ffx2config
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /Fe:ffx2_config_off_fixture.exe "%TEST_SRC%ffx2_config_fixture.cpp" "%TEST_SRC%..\ffx2_config_reader.cpp" "%TEST_SRC%..\ffx2_config.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_submenus.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if not "%errorlevel%"=="0" goto failed
.\ffx2_config_off_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /DFFX2_EXPERIMENTAL_CONFIG=1 /Fe:ffx2_config_fixture.exe "%TEST_SRC%ffx2_config_fixture.cpp" "%TEST_SRC%..\ffx2_config_reader.cpp" "%TEST_SRC%..\ffx2_config.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_submenus.cpp" "%TEST_SRC%..\settings.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF user32.lib
if not "%errorlevel%"=="0" goto failed
.\ffx2_config_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--ffx2-config" goto success
:ffx2lists
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /Fe:ffx2_lists_off_fixture.exe "%TEST_SRC%ffx2_lists_fixture.cpp" "%TEST_SRC%..\ffx2_list_reader.cpp" "%TEST_SRC%..\ffx2_grid_question.cpp" "%TEST_SRC%..\ffx2_field_text.cpp" "%TEST_SRC%..\ffx2_lists.cpp" "%TEST_SRC%..\ffx2_submenus.cpp" "%TEST_SRC%..\ffx2_config.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if not "%errorlevel%"=="0" goto failed
.\ffx2_lists_off_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /DFFX2_EXPERIMENTAL_LISTS=1 /Fe:ffx2_lists_fixture.exe "%TEST_SRC%ffx2_lists_fixture.cpp" "%TEST_SRC%..\ffx2_list_reader.cpp" "%TEST_SRC%..\ffx2_celsius_map.cpp" "%TEST_SRC%..\ffx2_grid_question.cpp" "%TEST_SRC%..\ffx2_field_text.cpp" "%TEST_SRC%..\ffx2_lists.cpp" "%TEST_SRC%..\ffx2_submenus.cpp" "%TEST_SRC%..\ffx2_config.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\settings.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF user32.lib
if not "%errorlevel%"=="0" goto failed
python "%TEST_SRC%ffx2_celsius_map_replay.py" ".\ffx2_lists_fixture.exe"
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--ffx2-lists" goto success
:ffx2shop
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /Fe:ffx2_shop_off_fixture.exe "%TEST_SRC%ffx2_shop_fixture.cpp" "%TEST_SRC%..\ffx2_shop_reader.cpp" "%TEST_SRC%..\ffx2_config.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_submenus.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if not "%errorlevel%"=="0" goto failed
.\ffx2_shop_off_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /DFFX2_EXPERIMENTAL_LISTS=1 /Fe:ffx2_shop_fixture.exe "%TEST_SRC%ffx2_shop_fixture.cpp" "%TEST_SRC%..\ffx2_shop_reader.cpp" "%TEST_SRC%..\ffx2_config.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_submenus.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if not "%errorlevel%"=="0" goto failed
.\ffx2_shop_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--ffx2-shop" goto success
:ffx2battle
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /Fe:ffx2_battle_off_fixture.exe "%TEST_SRC%ffx2_battle_fixture.cpp" "%TEST_SRC%..\ffx2_battle_reader.cpp" "%TEST_SRC%..\ffx2_battle_events.cpp" "%TEST_SRC%..\ffx2_scan.cpp" "%TEST_SRC%..\battle_announcements_owned.cpp" "%TEST_SRC%..\ffx2_battle.cpp" "%TEST_SRC%..\battle_review.cpp" "%TEST_SRC%..\ffx2_battle_party.cpp" "%TEST_SRC%..\ffx2_lists.cpp" "%TEST_SRC%..\ffx2_submenus.cpp" "%TEST_SRC%..\ffx2_config.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if not "%errorlevel%"=="0" goto failed
.\ffx2_battle_off_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /DFFX2_EXPERIMENTAL_BATTLE=1 /Fe:ffx2_battle_fixture.exe "%TEST_SRC%ffx2_battle_fixture.cpp" "%TEST_SRC%..\ffx2_battle_reader.cpp" "%TEST_SRC%..\ffx2_battle_events.cpp" "%TEST_SRC%..\ffx2_scan.cpp" "%TEST_SRC%..\battle_announcements_owned.cpp" "%TEST_SRC%..\ffx2_battle.cpp" "%TEST_SRC%..\battle_review.cpp" "%TEST_SRC%..\ffx2_battle_party.cpp" "%TEST_SRC%..\ffx2_lists.cpp" "%TEST_SRC%..\ffx2_submenus.cpp" "%TEST_SRC%..\ffx2_config.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\settings.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF user32.lib
if not "%errorlevel%"=="0" goto failed
.\ffx2_battle_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /DFFX2_EXPERIMENTAL_BATTLE=1 /Fe:ffx2_battle_results_fixture.exe "%TEST_SRC%ffx2_battle_results_fixture.cpp" "%TEST_SRC%..\status_review.cpp" "%TEST_SRC%..\selection_details.cpp" "%TEST_SRC%..\battle_result_rows.cpp" "%TEST_SRC%..\text_plan.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_config.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if errorlevel 1 goto failed
.\ffx2_battle_results_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--ffx2-battle" goto success
:ffx2save
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /Fe:ffx2_save_off_fixture.exe "%TEST_SRC%ffx2_save_fixture.cpp" "%TEST_SRC%..\ffx2_save_reader.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_config.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if errorlevel 1 goto failed
.\ffx2_save_off_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /Gy /W4 /WX /EHa /std:c++17 /MT /DFFX2_EXPERIMENTAL_LISTS=1 /Fe:ffx2_save_fixture.exe "%TEST_SRC%ffx2_save_fixture.cpp" "%TEST_SRC%..\ffx2_save_reader.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_config.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if errorlevel 1 goto failed
.\ffx2_save_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--ffx2-save" goto success
:ffx2fieldtext
cl /nologo /Gy /W4 /EHsc /std:c++17 /MT /Fe:ffx2_field_text_fixture.exe "%TEST_SRC%ffx2_field_text_fixture.cpp" "%TEST_SRC%..\ffx2_field_text.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if not "%errorlevel%"=="0" goto failed
.\ffx2_field_text_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /Gy /W4 /EHsc /std:c++17 /MT /Fe:ffx2_field_reader_off_fixture.exe "%TEST_SRC%ffx2_field_reader_fixture.cpp" "%TEST_SRC%..\ffx2_field_reader.cpp" "%TEST_SRC%..\ffx2_field_text.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if not "%errorlevel%"=="0" goto failed
.\ffx2_field_reader_off_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /Gy /W4 /EHsc /std:c++17 /MT /DFFX2_EXPERIMENTAL_FIELD_TEXT=1 /Fe:ffx2_field_reader_fixture.exe "%TEST_SRC%ffx2_field_reader_fixture.cpp" "%TEST_SRC%..\ffx2_field_reader.cpp" "%TEST_SRC%..\ffx2_field_text.cpp" "%TEST_SRC%..\ffx2_celsius_lift.cpp" "%TEST_SRC%..\ffx2_gagazet.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_config.cpp" %FFX2_TEXT_SOURCES% "%TEST_SRC%..\settings.cpp" /link /OPT:REF user32.lib
if not "%errorlevel%"=="0" goto failed
.\ffx2_field_reader_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--ffx2-field-text" goto success
:ffx2navigation
cl /nologo /W4 /WX /EHa /Gy /std:c++17 /MT  /Fe:ffx2_location_off.exe "%TEST_SRC%ffx2_location_fixture.cpp" "%TEST_SRC%..\ffx2_location.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_config.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if errorlevel 1 goto failed
.\ffx2_location_off.exe
if errorlevel 1 goto failed
cl /nologo /W4 /WX /EHa /Gy /std:c++17 /MT /DFFX2_EXPERIMENTAL_NAVIGATION=1 /Fe:ffx2_location.exe "%TEST_SRC%ffx2_location_fixture.cpp" "%TEST_SRC%..\ffx2_location.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_config.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if errorlevel 1 goto failed
.\ffx2_location.exe
if errorlevel 1 goto failed
cl /nologo /W4 /WX /EHa /Gy /std:c++17 /MT  /Fe:ffx2_nav_mesh.exe "%TEST_SRC%ffx2_nav_mesh_fixture.cpp" "%TEST_SRC%..\ffx2_nav_mesh.cpp" /link /OPT:REF
if errorlevel 1 goto failed
.\ffx2_nav_mesh.exe
if errorlevel 1 goto failed
cl /nologo /W4 /WX /EHa /Gy /std:c++17 /MT  /Fe:ffx2_nav_off.exe "%TEST_SRC%ffx2_nav_fixture.cpp" "%TEST_SRC%..\ffx2_nav.cpp" /link /OPT:REF
if errorlevel 1 goto failed
.\ffx2_nav_off.exe
if errorlevel 1 goto failed
cl /nologo /W4 /WX /EHa /Gy /std:c++17 /MT /DFFX_FIXTURE_SUPPLIES_JOIN /DFFX2_EXPERIMENTAL_NAVIGATION=1 /DFFX_READER_TEST /Fe:ffx2_nav.exe "%TEST_SRC%ffx2_nav_fixture.cpp" "%TEST_SRC%..\ffx2_lm.cpp" "%TEST_SRC%..\ffx2_lm_browser.cpp" "%TEST_SRC%..\ffx2_nav.cpp" "%TEST_SRC%..\nav_field.cpp" "%TEST_SRC%..\text_plan.cpp" "%TEST_SRC%..\wall_cues.cpp" "%TEST_SRC%..\nav_cues.cpp" "%TEST_SRC%..\butterfly_navigation.cpp" "%TEST_SRC%..\butterfly_paths.cpp" "%TEST_SRC%..\nav_browser.cpp" "%TEST_SRC%..\ffx2_nav_scene.cpp" "%TEST_SRC%..\ffx2_nav_names.cpp" "%TEST_SRC%..\ffx2_nav_walk.cpp" "%TEST_SRC%..\walk_arrival.cpp" "%TEST_SRC%..\walk_progress.cpp" "%TEST_SRC%..\ffx2_nav_mesh.cpp" "%TEST_SRC%..\ffx2_menu_reader.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_top_menu.cpp" "%TEST_SRC%..\ffx2_config.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF
if errorlevel 1 goto failed
.\ffx2_nav.exe
if errorlevel 1 goto failed
python "%TEST_SRC%ffx2_gagazet_replay.py" ".\ffx2_nav.exe"
if errorlevel 1 goto failed
if /I "%~1"=="--ffx2-navigation" goto success
if /I "%~1"=="--ffx2-text" goto success
:abi
cl /nologo /W4 /EHa /std:c++17 /MT /I"%MINHOOK_ROOT%\include" /Fe:hook_abi.exe "%TEST_SRC%hook_abi.cpp" "%TEST_SRC%..\hooks.cpp" "%TEST_SRC%..\owned_retirement.cpp" "%TEST_SRC%..\resource_reset.cpp" "%TEST_SRC%..\hook_calls.cpp" /link "%MINHOOK_ROOT%\bin\MinHook.x86.lib"
if not "%errorlevel%"=="0" goto failed
copy /Y "%MINHOOK_ROOT%\bin\MinHook.x86.dll" MinHook.x86.dll >nul
if not "%errorlevel%"=="0" goto failed
hook_abi.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--abi" goto success
:threading
cl /nologo /W4 /EHa /std:c++17 /MT /I"%MINHOOK_ROOT%\include" /Fe:hook_threading.exe "%TEST_SRC%hook_threading.cpp" "%TEST_SRC%..\hooks.cpp" "%TEST_SRC%..\owned_retirement.cpp" "%TEST_SRC%..\resource_reset.cpp" "%TEST_SRC%..\hook_calls.cpp" /link "%MINHOOK_ROOT%\bin\MinHook.x86.lib"
if not "%errorlevel%"=="0" goto failed
copy /Y "%MINHOOK_ROOT%\bin\MinHook.x86.dll" MinHook.x86.dll >nul
if not "%errorlevel%"=="0" goto failed
hook_threading.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--threading" goto success
:tail
cl /nologo /W4 /EHa /std:c++17 /MT /I"%MINHOOK_ROOT%\include" /Fe:hook_tail_fixture.exe "%TEST_SRC%hook_tail_fixture.cpp" "%TEST_SRC%..\hooks.cpp" "%TEST_SRC%..\owned_retirement.cpp" "%TEST_SRC%..\resource_reset.cpp" "%TEST_SRC%..\hook_calls.cpp" /link "%MINHOOK_ROOT%\bin\MinHook.x86.lib"
if not "%errorlevel%"=="0" goto failed
copy /Y "%MINHOOK_ROOT%\bin\MinHook.x86.dll" MinHook.x86.dll >nul
if not "%errorlevel%"=="0" goto failed
hook_tail_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--tail" goto success
:overflow
cl /nologo /W4 /EHa /std:c++17 /MT /I"%MINHOOK_ROOT%\include" /Fe:hook_overflow_fixture.exe "%TEST_SRC%hook_overflow_fixture.cpp" "%TEST_SRC%..\hooks.cpp" "%TEST_SRC%..\owned_retirement.cpp" "%TEST_SRC%..\resource_reset.cpp" "%TEST_SRC%..\hook_calls.cpp" /link "%MINHOOK_ROOT%\bin\MinHook.x86.lib"
if not "%errorlevel%"=="0" goto failed
copy /Y "%MINHOOK_ROOT%\bin\MinHook.x86.dll" MinHook.x86.dll >nul
if not "%errorlevel%"=="0" goto failed
hook_overflow_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--overflow" goto success
:hookbatch
cl /nologo /W4 /EHa /std:c++17 /MT /I"%MINHOOK_ROOT%\include" /Fe:hook_batch_fixture.exe "%TEST_SRC%hook_batch_fixture.cpp" "%TEST_SRC%..\hooks.cpp" "%TEST_SRC%..\owned_retirement.cpp" "%TEST_SRC%..\resource_reset.cpp" "%TEST_SRC%..\hook_calls.cpp" /link "%MINHOOK_ROOT%\bin\MinHook.x86.lib"
if not "%errorlevel%"=="0" goto failed
copy /Y "%MINHOOK_ROOT%\bin\MinHook.x86.dll" MinHook.x86.dll >nul
if not "%errorlevel%"=="0" goto failed
hook_batch_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--hook-batch" goto success
:nativeactions
cl /nologo /W4 /EHa /std:c++17 /MT /I"%MINHOOK_ROOT%\include" /Fe:hook_native_actions_fixture.exe "%TEST_SRC%hook_native_actions_fixture.cpp" "%TEST_SRC%..\hooks.cpp" "%TEST_SRC%..\owned_retirement.cpp" "%TEST_SRC%..\resource_reset.cpp" "%TEST_SRC%..\hook_calls.cpp" /link "%MINHOOK_ROOT%\bin\MinHook.x86.lib"
if not "%errorlevel%"=="0" goto failed
copy /Y "%MINHOOK_ROOT%\bin\MinHook.x86.dll" MinHook.x86.dll >nul
if not "%errorlevel%"=="0" goto failed
hook_native_actions_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--native-actions" goto success
:retirement
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_RETIREMENT_TEST /Fe:owned_retirement_fixture.exe "%TEST_SRC%owned_retirement_fixture.cpp" "%TEST_SRC%..\owned_retirement.cpp" "%TEST_SRC%..\resource_reset.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
owned_retirement_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--retirement" goto success
:jecht
if exist "%FFX_EVIDENCE_ROOT%\offline-output\FFX\20261003_audit\files" goto jecht_have
echo ERROR: jecht needs "%FFX_EVIDENCE_ROOT%\offline-output\FFX\20261003_audit\files"
goto failed
:jecht_have
cl /nologo /W4 /WX /O2 /EHa /std:c++17 /MT /DFFX_READER_TEST /Fe:jecht_fixture.exe "%TEST_SRC%jecht_fixture.cpp" "%TEST_SRC%..\jecht.cpp" "%TEST_SRC%..\jecht_voice.cpp" "%TEST_SRC%..\lightning.cpp" "%TEST_SRC%..\atel_resources.cpp" "%TEST_SRC%..\atel.cpp" "%TEST_SRC%..\navigation_targets.cpp" /link user32.lib /STACK:2097152
if not "%errorlevel%"=="0" goto failed
jecht_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--jecht" goto success
:lightning
if exist "%FFX_EVIDENCE_ROOT%\offline-output\FFX\20261003_audit\files" goto lightning_have
echo ERROR: lightning needs "%FFX_EVIDENCE_ROOT%\offline-output\FFX\20261003_audit\files"
goto failed
:lightning_have
cl /nologo /W4 /WX /O2 /EHa /std:c++17 /MT /DFFX_READER_TEST /Fe:lightning_fixture.exe "%TEST_SRC%lightning_fixture.cpp" "%TEST_SRC%..\lightning.cpp" "%TEST_SRC%..\atel_resources.cpp" "%TEST_SRC%..\atel.cpp" "%TEST_SRC%..\navigation_targets.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
lightning_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--lightning" goto success
:console
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_DEV_UTILITIES /Fe:utility_console_fixture.exe "%TEST_SRC%utility_console_fixture.cpp" /link user32.lib gdi32.lib
if not "%errorlevel%"=="0" goto failed
utility_console_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--console" goto success
:warpflag
cl /nologo /W4 /WX /O2 /EHa /std:c++17 /MT /DFFX_READER_TEST /Fe:warp_flag_fixture.exe "%TEST_SRC%warp_flag_fixture.cpp" "%TEST_SRC%..\utility_memory.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
warp_flag_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--warp-flag" goto success
:profile
cl /nologo /W4 /EHa /std:c++17 /MT /Fe:profile_extensions_fixture.exe "%TEST_SRC%profile_extensions_fixture.cpp" "%TEST_SRC%..\profile_extensions.cpp" "%TEST_SRC%..\profile_dependencies.cpp"
if not "%errorlevel%"=="0" goto failed
profile_extensions_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--profile" goto success
:startup
cl /nologo /W4 /EHa /std:c++17 /MT /Fe:proxy_startup_fixture.exe "%TEST_SRC%proxy_startup_fixture.cpp" "%TEST_SRC%..\..\proxy\dinput8_proxy.cpp" /link dxguid.lib
if not "%errorlevel%"=="0" goto failed
proxy_startup_fixture.exe
if not "%errorlevel%"=="0" goto failed
proxy_startup_fixture.exe --speech
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--startup" goto success
:accessibility
cl /nologo /W4 /EHsc /std:c++17 /MT /DFFX_READER_TEST /Fe:accessibility_fixture.exe "%TEST_SRC%accessibility_fixture.cpp" "%TEST_SRC%..\mod_menu.cpp" "%TEST_SRC%..\text_plan.cpp" "%TEST_SRC%..\settings.cpp" "%TEST_SRC%..\controller_bindings.cpp" "%TEST_SRC%..\utility_text.cpp" "%TEST_SRC%..\utility_text_plans.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
accessibility_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /EHsc /std:c++17 /MT /DFFX_READER_TEST /DFFX2_EXPERIMENTAL_BATTLE=1 /DFFX_FIXTURE_SUPPLIES_JOIN /Gy /DFFX2_EXPERIMENTAL_FIELD_TEXT=1 /DFFX2_EXPERIMENTAL_NAVIGATION=1 /Fe:ffx2_accessibility_fixture.exe "%TEST_SRC%accessibility_fixture.cpp" "%TEST_SRC%..\mod_menu.cpp" "%TEST_SRC%..\text_plan.cpp" "%TEST_SRC%..\settings.cpp" "%TEST_SRC%..\controller_bindings.cpp" "%TEST_SRC%..\utility_text.cpp" "%TEST_SRC%..\utility_text_plans.cpp" "%TEST_SRC%..\ffx2_table_text.cpp" "%TEST_SRC%..\ffx2_config.cpp" %FFX2_TEXT_SOURCES% /link /OPT:REF user32.lib
if errorlevel 1 goto failed
ffx2_accessibility_fixture.exe
if errorlevel 1 goto failed
if /I "%~1"=="--accessibility" goto success
:sphere
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_READER_TEST /Fe:sphere_fixture.exe "%TEST_SRC%sphere_fixture.cpp" "%TEST_SRC%..\sphere_paths.cpp" "%TEST_SRC%..\sphere_sections.cpp" "%TEST_SRC%..\sphere_expert.cpp" "%TEST_SRC%..\sphere_orientation.cpp" "%TEST_SRC%..\sphere_planner.cpp" "%TEST_SRC%..\settings.cpp" "%TEST_SRC%..\owned_retirement.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
sphere_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--sphere" goto success
:controller
copy /Y "%REPO_ROOT%\install\native\SDL3.dll" SDL3.dll >nul
if not "%errorlevel%"=="0" goto failed
set CONTROLLER_FIXTURE="%TEST_SRC%controller_bridge_fixture.cpp" "%TEST_SRC%..\controller.cpp" "%TEST_SRC%..\controller_bindings.cpp" "%TEST_SRC%..\sdl_runtime.cpp" "%TEST_SRC%..\physical_gamepad.cpp" "%TEST_SRC%..\settings.cpp" /link "%REPO_ROOT%\install\sdl3-x86\SDL3.lib" xinput.lib user32.lib
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_READER_TEST /I"%SDL3_SOURCE%\include" /Fe:controller_bridge_fixture.exe %CONTROLLER_FIXTURE%
if not "%errorlevel%"=="0" goto failed
controller_bridge_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_READER_TEST /I"%SDL3_SOURCE%\include" /DFFX2_EXPERIMENTAL_NAVIGATION=1 /Fe:ffx2_controller_bridge_fixture.exe %CONTROLLER_FIXTURE%
if not "%errorlevel%"=="0" goto failed
ffx2_controller_bridge_fixture.exe --ffx2
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--controller" goto success
:navigationservice
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /Fe:nav_browser_fixture.exe "%TEST_SRC%nav_browser_fixture.cpp" "%TEST_SRC%..\nav_browser.cpp"
if errorlevel 1 goto failed
nav_browser_fixture.exe
if errorlevel 1 goto failed
if not exist "%FFX_EVIDENCE_ROOT%\offline-output\FFX\20261003_audit\files\ffx_ps2\ffx\master\jppc\event\obj\kl\klyt1000\klyt1000.ebp" goto navigationservice_missing
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_READER_TEST /DFFX_RETIREMENT_TEST /Fe:navigation_service_fixture.exe "%TEST_SRC%navigation_service_fixture.cpp" "%TEST_SRC%..\navigation.cpp" "%TEST_SRC%..\nav_browser.cpp" "%TEST_SRC%..\puzzle_guide_owned.cpp" "%TEST_SRC%..\bevelle_rail_plan.cpp" "%TEST_SRC%..\puzzle_guide_targets.cpp" "%TEST_SRC%..\navigation_scene.cpp" "%TEST_SRC%..\navigation_observations.cpp" "%TEST_SRC%..\navigation_intents.cpp" "%TEST_SRC%..\utility_memory.cpp" "%TEST_SRC%..\pedestal_rules.cpp" "%TEST_SRC%..\reachability_capture.cpp" "%TEST_SRC%..\reachability_worker.cpp" "%TEST_SRC%..\nav_memory.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp" "%TEST_SRC%..\exit_labels.cpp" "%TEST_SRC%..\navigation_labels.cpp" "%TEST_SRC%..\nav_interactions.cpp" "%TEST_SRC%..\navigation_targets.cpp" "%TEST_SRC%..\atel.cpp" "%TEST_SRC%..\atel_memory.cpp" "%TEST_SRC%..\atel_resources.cpp" "%TEST_SRC%..\utility_text.cpp" "%TEST_SRC%..\owned_retirement.cpp" "%TEST_SRC%..\nav_cues.cpp" "%TEST_SRC%..\butterfly_navigation.cpp" "%TEST_SRC%..\butterfly_paths.cpp" "%TEST_SRC%..\swimming_navigation.cpp" "%TEST_SRC%..\swimming_route.cpp" /link user32.lib
if errorlevel 1 goto failed
navigation_service_fixture.exe
if errorlevel 1 goto failed
goto navigationservice_done
:navigationservice_missing
echo ERROR: navigation service needs retained field EV assets
goto failed
:navigationservice_done
if /I "%~1"=="--navigation-service" goto success
:navigationaudio
cl /nologo /W4 /EHsc /std:c++17 /MT /DFFX_READER_TEST /Fe:navigation_cancel_fixture.exe "%TEST_SRC%navigation_cancel_fixture.cpp" "%TEST_SRC%..\auto_walk.cpp" "%TEST_SRC%..\walk_arrival.cpp" "%TEST_SRC%..\walk_progress.cpp" "%TEST_SRC%..\movement_keys.cpp" "%TEST_SRC%..\game_binding_input.cpp" "%TEST_SRC%..\nav_cues.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp" "%TEST_SRC%..\butterfly_navigation.cpp" "%TEST_SRC%..\swimming_route.cpp" "%TEST_SRC%..\butterfly_paths.cpp" "%TEST_SRC%..\owned_retirement.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
navigation_cancel_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /Fe:navigation_order_fixture.exe "%TEST_SRC%navigation_order_fixture.cpp"
if not "%errorlevel%"=="0" goto failed
navigation_order_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /Fe:route_format_fixture.exe "%TEST_SRC%route_format_fixture.cpp"
if not "%errorlevel%"=="0" goto failed
route_format_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /DFFX_READER_TEST /Fe:reachability_cache_fixture.exe "%TEST_SRC%reachability_cache_fixture.cpp" "%TEST_SRC%..\reachability_worker.cpp"
if not "%errorlevel%"=="0" goto failed
reachability_cache_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--navigation-audio" copy /Y "%REPO_ROOT%\install\native\SDL3.dll" SDL3.dll >nul
pushd "%TEST_SRC%.."
rc /nologo /fo "%TEST_BUILD%\test_audio.res" audio_assets.rc
set "RESOURCE_RESULT=%errorlevel%"
popd
if not "%RESOURCE_RESULT%"=="0" goto failed
cl /nologo /W4 /EHsc /std:c++17 /MT /DFFX_READER_TEST /I"%SDL3_SOURCE%\include" /DFFX2_EXPERIMENTAL_FIELD_TEXT=1 /Fe:nav_audio_fixture.exe "%TEST_SRC%nav_audio_fixture.cpp" "%TEST_SRC%..\nav_audio.cpp" "%TEST_SRC%..\sdl_runtime.cpp" "%TEST_SRC%..\settings.cpp" /link test_audio.res "%REPO_ROOT%\install\sdl3-x86\SDL3.lib" user32.lib
if not "%errorlevel%"=="0" goto failed
nav_audio_fixture.exe
if not "%errorlevel%"=="0" goto failed
:navigationcues
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /DFFX_READER_TEST /Fe:navigation_observations_fixture.exe "%TEST_SRC%navigation_observations_fixture.cpp" "%TEST_SRC%..\navigation_observations.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
navigation_observations_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--navigation-observations" goto success
cl /nologo /W4 /EHsc /std:c++17 /MT /Fe:nav_cues_fixture.exe "%TEST_SRC%nav_cues_fixture.cpp" "%TEST_SRC%..\nav_cues.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp" "%TEST_SRC%..\butterfly_navigation.cpp" "%TEST_SRC%..\swimming_route.cpp" "%TEST_SRC%..\butterfly_paths.cpp" "%TEST_SRC%..\owned_retirement.cpp"
if not "%errorlevel%"=="0" goto failed
nav_cues_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--navigation-cues" goto success
if /I "%~1"=="--navigation-audio" goto success
:butterflies
if exist "%FFX_EVIDENCE_ROOT%\offline-output\FFX\20261003_audit\files" goto butterflies_have
echo ERROR: butterflies needs "%FFX_EVIDENCE_ROOT%\offline-output\FFX\20261003_audit\files"
goto failed
:butterflies_have
cl /nologo /W4 /WX /O2 /EHa /DFFX_READER_TEST /std:c++17 /MT /Fe:butterfly_fixture.exe "%TEST_SRC%butterfly_fixture.cpp" "%TEST_SRC%..\butterfly.cpp" "%TEST_SRC%..\atel.cpp" "%TEST_SRC%..\atel_resources.cpp" "%TEST_SRC%..\butterfly_processing.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
butterfly_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /O2 /EHsc /std:c++17 /MT /Fe:butterfly_paths_fixture.exe "%TEST_SRC%butterfly_paths_fixture.cpp" "%TEST_SRC%..\butterfly_paths.cpp" "%TEST_SRC%..\nav_geometry.cpp"
if not "%errorlevel%"=="0" goto failed
butterfly_paths_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--butterflies" goto success

:minigames
if exist "%FFX_EVIDENCE_ROOT%\offline-output\FFX\20261003_audit\files" goto minigames_have
echo ERROR: minigames needs "%FFX_EVIDENCE_ROOT%\offline-output\FFX\20261003_audit\files"
goto failed
:minigames_have
cl /nologo /W4 /WX /O2 /EHa /std:c++17 /MT /DFFX_READER_TEST /Fe:minigame_fixture.exe "%TEST_SRC%minigame_fixture.cpp" "%TEST_SRC%..\minigames.cpp" "%TEST_SRC%..\minigame_memory.cpp" "%TEST_SRC%..\atel_resources.cpp" "%TEST_SRC%..\atel.cpp" "%TEST_SRC%..\navigation_targets.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
minigame_fixture.exe
if not "%errorlevel%"=="0" goto failed
minigame_fixture.exe --installed-profile
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--minigames" goto success
:readers
if exist "%FFX_EVIDENCE_ROOT%\native\hudTextureClipBody.bin" goto readers_have
echo ERROR: readers needs "%FFX_EVIDENCE_ROOT%\native\hudTextureClipBody.bin"
goto failed
:readers_have
rem Absolute source paths in a deep worktree can exceed cmd.exe's 8191-character limit.
>reader_sources.rsp echo "%TEST_SRC%reader_fixture.cpp" "%TEST_SRC%..\text.cpp" "%TEST_SRC%..\game_text.cpp" "%TEST_SRC%..\game_text_readers.cpp" "%TEST_SRC%..\field_menus.cpp" "%TEST_SRC%..\save_load_menu.cpp" "%TEST_SRC%..\field_details.cpp" "%TEST_SRC%..\field_targets.cpp" "%TEST_SRC%..\naming.cpp" "%TEST_SRC%..\aeon_attributes.cpp" "%TEST_SRC%..\navigation.cpp" "%TEST_SRC%..\nav_browser.cpp" "%TEST_SRC%..\puzzle_guide_owned.cpp" "%TEST_SRC%..\bevelle_rail_plan.cpp" "%TEST_SRC%..\puzzle_guide_targets.cpp" "%TEST_SRC%..\navigation_scene.cpp" "%TEST_SRC%..\navigation_observations.cpp" "%TEST_SRC%..\navigation_intents.cpp" "%TEST_SRC%..\utility_memory.cpp" "%TEST_SRC%..\pedestal_rules.cpp"
if errorlevel 1 goto failed
>>reader_sources.rsp echo "%TEST_SRC%..\reachability_capture.cpp" "%TEST_SRC%..\reachability_worker.cpp" "%TEST_SRC%..\nav_memory.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp" "%TEST_SRC%..\nav_exits.cpp" "%TEST_SRC%..\exit_labels.cpp" "%TEST_SRC%..\swimming_navigation.cpp" "%TEST_SRC%..\navigation_labels.cpp" "%TEST_SRC%..\nav_interactions.cpp" "%TEST_SRC%..\nav_facing.cpp" "%TEST_SRC%..\navigation_targets.cpp" "%TEST_SRC%..\atel.cpp" "%TEST_SRC%..\atel_memory.cpp" "%TEST_SRC%..\atel_resources.cpp" "%TEST_SRC%..\messages.cpp" "%TEST_SRC%..\message_text.cpp" "%TEST_SRC%..\button_glyphs.cpp" "%TEST_SRC%..\field_controls.cpp" "%TEST_SRC%..\dialogue_voice.cpp"
if errorlevel 1 goto failed
>>reader_sources.rsp echo "%TEST_SRC%..\movie_dialogue.cpp" "%TEST_SRC%..\help.cpp" "%TEST_SRC%..\monster_arena.cpp" "%TEST_SRC%..\copied_text.cpp" "%TEST_SRC%..\copied_controls.cpp" "%TEST_SRC%..\intro_cue.cpp" "%TEST_SRC%..\airship_search.cpp" "%TEST_SRC%..\airship_destinations.cpp" "%TEST_SRC%..\game_binding_input.cpp" "%TEST_SRC%..\system_menus.cpp" "%TEST_SRC%..\system_menu_capture.cpp" "%TEST_SRC%..\ready_text.cpp" "%TEST_SRC%..\status_review.cpp" "%TEST_SRC%..\status_grid.cpp" "%TEST_SRC%..\shops.cpp" "%TEST_SRC%..\confirmations.cpp" "%TEST_SRC%..\esc_settings.cpp" "%TEST_SRC%..\sphere_grid.cpp" "%TEST_SRC%..\sphere_jump.cpp" "%TEST_SRC%..\sphere_data.cpp"
if errorlevel 1 goto failed
>>reader_sources.rsp echo "%TEST_SRC%..\sphere_paths.cpp" "%TEST_SRC%..\sphere_sections.cpp" "%TEST_SRC%..\sphere_expert.cpp" "%TEST_SRC%..\sphere_orientation.cpp" "%TEST_SRC%..\sphere_planner.cpp" "%TEST_SRC%..\sphere_owned.cpp" "%TEST_SRC%..\sphere_text.cpp" "%TEST_SRC%..\battle.cpp" "%TEST_SRC%..\battle_lists.cpp" "%TEST_SRC%..\battle_hud.cpp" "%TEST_SRC%..\battle_review.cpp" "%TEST_SRC%..\battle_graphics.cpp" "%TEST_SRC%..\battle_sensor.cpp" "%TEST_SRC%..\battle_announcements.cpp" "%TEST_SRC%..\battle_results.cpp" "%TEST_SRC%..\battle_result_rows.cpp" "%TEST_SRC%..\equipment_overflow.cpp" "%TEST_SRC%..\battle_status.cpp" "%TEST_SRC%..\status_animation.cpp" "%TEST_SRC%..\overdrive.cpp"
if errorlevel 1 goto failed
>>reader_sources.rsp echo "%TEST_SRC%..\game_details.cpp" "%TEST_SRC%..\selection_details.cpp" "%TEST_SRC%..\esc_details.cpp" "%TEST_SRC%..\esc_capture.cpp" "%TEST_SRC%..\text_plan.cpp" "%TEST_SRC%..\ready_game_text.cpp" "%TEST_SRC%..\settings.cpp" "%TEST_SRC%..\butterfly_navigation.cpp" "%TEST_SRC%..\swimming_route.cpp" "%TEST_SRC%..\butterfly_paths.cpp" "%TEST_SRC%..\owned_retirement.cpp" "%TEST_SRC%..\utility_text.cpp" "%TEST_SRC%..\utility_text_plans.cpp"
if errorlevel 1 goto failed
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_READER_TEST /Fe:reader_fixture.exe @reader_sources.rsp /link user32.lib gdi32.lib
if not "%errorlevel%"=="0" goto failed
reader_fixture.exe
if not "%errorlevel%"=="0" goto failed
reader_fixture.exe --installed-profile
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--readers" goto success
:reachability
if exist "%FFX_EVIDENCE_ROOT%\native\collisionReplayBody.bin" goto reachability_have
echo ERROR: reachability needs "%FFX_EVIDENCE_ROOT%\native\collisionReplayBody.bin"
goto failed
:reachability_have
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /c /DdestinationUnreachable=fixtureDestination /Fo:reachability_zones.obj "%TEST_SRC%..\nav_zones.cpp"
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /DFFX_READER_TEST /Fe:reachability_fixture.exe "%TEST_SRC%reachability_fixture.cpp" "%TEST_SRC%..\reachability_capture.cpp" "%TEST_SRC%..\reachability_worker.cpp" "%TEST_SRC%..\nav_geometry.cpp" reachability_zones.obj
if not "%errorlevel%"=="0" goto failed
reachability_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /Fe:owned_mesh_decoder_fixture.exe "%TEST_SRC%owned_mesh_decoder_fixture.cpp"
if not "%errorlevel%"=="0" goto failed
owned_mesh_decoder_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--reachability" goto success
:sinroutes
if /I not "%~1"=="--sin-routes" goto navigationgeometry
if exist "%FFX_EVIDENCE_ROOT%\offline-output\sin_routes_20261020\triangles.bin" goto sinroutes_have
echo ERROR: sinroutes needs "%FFX_EVIDENCE_ROOT%\offline-output\sin_routes_20261020\triangles.bin"
goto failed
:sinroutes_have
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /MT /Fe:sin_route_fixture.exe "%TEST_SRC%sin_route_fixture.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp"
if not "%errorlevel%"=="0" goto failed
sin_route_fixture.exe > sin-production-routes.json
if not "%errorlevel%"=="0" goto failed
goto success
:sinlatermaps
if exist "%FFX_EVIDENCE_ROOT%\native\collisionReplayBody.bin" goto sinlatermaps_have
echo ERROR: sinlatermaps needs "%FFX_EVIDENCE_ROOT%\native\collisionReplayBody.bin"
goto failed
:sinlatermaps_have
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /MT /Fe:sin_later_maps_fixture.exe "%TEST_SRC%sin_later_maps_fixture.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp"
if not "%errorlevel%"=="0" goto failed
sin_later_maps_fixture.exe > sin-later-production-routes.json
if not "%errorlevel%"=="0" goto failed
goto success
:minigamecompletion
if /I not "%~1"=="--minigame-completion" goto sincollection
if exist "%FFX_EVIDENCE_ROOT%\offline-output\minigames_20261007_104142\manifest.json" goto minigamecompletion_have
echo ERROR: minigamecompletion needs "%FFX_EVIDENCE_ROOT%\offline-output\minigames_20261007_104142\manifest.json"
goto failed
:minigamecompletion_have
python "%TEST_SRC%prepare_minigame_completion.py"
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /WX /O2 /EHa /std:c++17 /MT /DFFX_READER_TEST /Fe:minigame_completion_fixture.exe "%TEST_SRC%minigame_completion_fixture.cpp" "%TEST_SRC%..\minigame_completion.cpp" "%TEST_SRC%..\utility_memory.cpp" "%TEST_SRC%..\utility_text.cpp" "%TEST_SRC%..\atel_resources.cpp" "%TEST_SRC%..\atel.cpp" "%TEST_SRC%..\navigation_targets.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
minigame_completion_fixture.exe
if not "%errorlevel%"=="0" goto failed
goto success
:sincollection
if /I not "%~1"=="--sin-collection" goto navigationgeometry
if exist "%FFX_EVIDENCE_ROOT%\offline-output\sin_collection_20261020\floatGet-table.bin" goto sincollection_have
echo ERROR: sincollection needs "%FFX_EVIDENCE_ROOT%\offline-output\sin_collection_20261020\floatGet-table.bin"
goto failed
:sincollection_have
cl /nologo /W4 /WX /O2 /EHa /std:c++17 /MT /DFFX_READER_TEST /Fe:sin_collection_fixture.exe "%TEST_SRC%sin_collection_fixture.cpp" "%TEST_SRC%..\sin_collection.cpp" "%TEST_SRC%..\utility_memory.cpp" "%TEST_SRC%..\utility_text.cpp" "%TEST_SRC%..\atel_resources.cpp" "%TEST_SRC%..\atel.cpp" "%TEST_SRC%..\navigation_targets.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
sin_collection_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /WX /O2 /EHa /std:c++17 /MT /I"%MINHOOK_ROOT%\include" /Fe:sin_collection_hook_fixture.exe "%TEST_SRC%sin_collection_hook_fixture.cpp" "%TEST_SRC%..\sin_collection.cpp" "%TEST_SRC%..\utility_text.cpp" "%TEST_SRC%..\hooks.cpp" "%TEST_SRC%..\owned_retirement.cpp" "%TEST_SRC%..\resource_reset.cpp" "%TEST_SRC%..\hook_calls.cpp" /link "%MINHOOK_ROOT%\bin\MinHook.x86.lib"
if not "%errorlevel%"=="0" goto failed
copy /Y "%MINHOOK_ROOT%\bin\MinHook.x86.dll" MinHook.x86.dll >nul
if not "%errorlevel%"=="0" goto failed
sin_collection_hook_fixture.exe
if not "%errorlevel%"=="0" goto failed
goto success
:navigationgeometry
if exist "%FFX_EVIDENCE_ROOT%\offline-output\gagazet_cross_water_20261016" goto navigationgeometry_have
echo ERROR: navigationgeometry needs "%FFX_EVIDENCE_ROOT%\offline-output\gagazet_cross_water_20261016"
goto failed
:navigationgeometry_have
if not exist "%FFX_EVIDENCE_ROOT%\kilika-floor\triangles.bin" goto kilika_floor_missing
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /Fe:kilika_floor_fixture.exe "%TEST_SRC%kilika_floor_fixture.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp"
if errorlevel 1 goto failed
kilika_floor_fixture.exe
if errorlevel 1 goto failed
goto kilika_floor_done
:kilika_floor_missing
echo ERROR: Kilika original floor needs separately retained kilika-floor inputs
goto failed
:kilika_floor_done
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /MT /Fe:cross_water_fixture.exe "%TEST_SRC%cross_water_fixture.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp"
if not "%errorlevel%"=="0" goto failed
cross_water_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /EHsc /std:c++17 /MT /Fe:navigation_fixture.exe "%TEST_SRC%navigation_fixture.cpp" "%TEST_SRC%..\atel.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp"
if not "%errorlevel%"=="0" goto failed
navigation_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--navigation-geometry" goto success
:pedestal
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_READER_TEST /DFFX_RETIREMENT_TEST /Fe:pedestal_fixture.exe "%TEST_SRC%pedestal_fixture.cpp" "%TEST_SRC%..\pedestal_rules.cpp" "%TEST_SRC%..\pedestal_state.cpp" "%TEST_SRC%..\pedestal_keys.cpp" "%TEST_SRC%..\game_binding_input.cpp" "%TEST_SRC%..\pedestal_input.cpp" "%TEST_SRC%..\nav_interactions.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp" "%TEST_SRC%..\owned_retirement.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
pedestal_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_READER_TEST /DFFX_RETIREMENT_TEST /Fe:pedestal_walk_fixture.exe "%TEST_SRC%pedestal_walk_fixture.cpp" "%TEST_SRC%..\pedestal_rules.cpp" "%TEST_SRC%..\pedestal_state.cpp" "%TEST_SRC%..\pedestal_keys.cpp" "%TEST_SRC%..\game_binding_input.cpp" "%TEST_SRC%..\pedestal_input.cpp" "%TEST_SRC%..\auto_walk.cpp" "%TEST_SRC%..\walk_arrival.cpp" "%TEST_SRC%..\walk_progress.cpp" "%TEST_SRC%..\nav_interactions.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp" "%TEST_SRC%..\owned_retirement.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
pedestal_walk_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--pedestal" goto success
:review
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /Fe:walk_owner_fixture.exe "%TEST_SRC%walk_owner_fixture.cpp" "%TEST_SRC%..\walk_arrival.cpp" "%TEST_SRC%..\walk_progress.cpp"
if errorlevel 1 goto failed
walk_owner_fixture.exe
if errorlevel 1 goto failed
cl /nologo /W4 /EHsc /std:c++17 /MT /Fe:context_fixture.exe "%TEST_SRC%context_fixture.cpp" "%TEST_SRC%..\game_context.cpp"
if not "%errorlevel%"=="0" goto failed
context_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /EHsc /std:c++17 /MT /DFFX_READER_TEST /Fe:auto_walk_fixture.exe "%TEST_SRC%auto_walk_fixture.cpp" "%TEST_SRC%..\auto_walk.cpp" "%TEST_SRC%..\walk_arrival.cpp" "%TEST_SRC%..\walk_progress.cpp" "%TEST_SRC%..\movement_keys.cpp" "%TEST_SRC%..\game_binding_input.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
auto_walk_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /EHsc /std:c++17 /MT /Fe:blitz_review_fixture.exe "%TEST_SRC%blitz_review_fixture.cpp" "%TEST_SRC%..\blitz_review.cpp" "%TEST_SRC%..\text_plan.cpp"
if not "%errorlevel%"=="0" goto failed
blitz_review_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /EHsc /std:c++17 /MT /Fe:battle_target_text_fixture.exe "%TEST_SRC%battle_target_text_fixture.cpp" "%TEST_SRC%..\text_plan.cpp"
if not "%errorlevel%"=="0" goto failed
battle_target_text_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--review" goto success
:input
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_READER_TEST /Fe:input_fixture.exe "%TEST_SRC%input_fixture.cpp" "%TEST_SRC%..\input.cpp" "%TEST_SRC%..\direct_input.cpp" "%TEST_SRC%..\bevelle_rail.cpp" "%TEST_SRC%..\bevelle_rail_plan.cpp" /link user32.lib dxguid.lib
if not "%errorlevel%"=="0" goto failed
input_fixture.exe
if not "%errorlevel%"=="0" goto failed
cl /nologo /W4 /WX /EHa /std:c++17 /MT /Fe:direct_keyboard_fixture.exe "%TEST_SRC%direct_keyboard_fixture.cpp" "%TEST_SRC%..\direct_input.cpp" /link user32.lib dxguid.lib
if not "%errorlevel%"=="0" goto failed
copy /Y "%MINHOOK_ROOT%\bin\MinHook.x86.dll" MinHook.x86.dll >nul
if not "%errorlevel%"=="0" goto failed
direct_keyboard_fixture.exe
if not "%errorlevel%"=="0" goto failed
:inputadapter
cl /nologo /W4 /WX /EHa /std:c++17 /MT /Fe:direct_input_adapter_fixture.exe "%TEST_SRC%direct_input_adapter_fixture.cpp" "%TEST_SRC%..\direct_input.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
direct_input_adapter_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--input-adapter" goto success
if /I "%~1"=="--input" goto success
if exist "%REPO_ROOT%\install\native\dinput8.dll" goto proxy_have
echo ERROR: proxy-forwarding needs "%REPO_ROOT%\install\native\dinput8.dll" (run src\proxy\build_dinput8.bat)
goto failed
:proxy_have
cl /nologo /W4 /EHsc /MT /Fe:proxy_forwarding.exe "%TEST_SRC%proxy_forwarding.cpp" /link dxguid.lib
if not "%errorlevel%"=="0" goto failed
copy /Y "%REPO_ROOT%\install\native\dinput8.dll" dinput8.dll >nul
if not "%errorlevel%"=="0" goto failed
copy /Y "%REPO_ROOT%\install\native\MinHook.x86.dll" MinHook.x86.dll >nul
if not "%errorlevel%"=="0" goto failed
proxy_forwarding.exe
if not "%errorlevel%"=="0" goto failed
:utilities
:devpipe
cl /nologo /W4 /WX /EHa /std:c++17 /MT /DFFX_READER_TEST /DFFX_DEV_UTILITIES /Fe:dev_pipe_fixture.exe "%TEST_SRC%dev_pipe_fixture.cpp" "%TEST_SRC%..\dev_pipe.cpp" "%TEST_SRC%..\utility_text.cpp" /link user32.lib advapi32.lib
if not "%errorlevel%"=="0" goto failed
dev_pipe_fixture.exe
if not "%errorlevel%"=="0" goto failed
if /I "%~1"=="--dev-pipe" goto success
cl /nologo /W4 /WX /EHsc /std:c++17 /MT /Fe:utility_control_fixture.exe "%TEST_SRC%utility_control_fixture.cpp" "%TEST_SRC%..\utility_scripts.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
utility_control_fixture.exe
if not "%errorlevel%"=="0" goto failed
call :utility_fixtures /DFFX_UTILITY_COMMAND_FIXTURE
if not "%errorlevel%"=="0" goto failed
if exist "%FFX_EVIDENCE_ROOT%\offline-output\FFX\20261003_audit\maps_v3.json" goto utilities_have
echo ERROR: utilities needs "%FFX_EVIDENCE_ROOT%\offline-output\FFX\20261003_audit\maps_v3.json"
goto failed
:utilities_have
python "%TEST_SRC%prepare_utilities.py"
if not "%errorlevel%"=="0" goto failed
call :utility_fixtures
if not "%errorlevel%"=="0" goto failed
goto success
:sdlowner
call "%~dp0run_sdl_owner_tests.bat"
exit /b %errorlevel%
:atelresources
cl /nologo /W4 /EHsc /std:c++17 /MT /DFFX_READER_TEST /Fe:atel_resources_fixture.exe "%TEST_SRC%atel_resources_fixture.cpp" "%TEST_SRC%..\atel_resources.cpp" "%TEST_SRC%..\atel.cpp" "%TEST_SRC%..\navigation_targets.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto failed
atel_resources_fixture.exe
if not "%errorlevel%"=="0" goto failed
:success
popd
exit /b 0
:settingsdefaults
rem Keep settings-file tests isolated from other fixture executable settings.
if not exist settings-defaults mkdir settings-defaults
pushd settings-defaults
cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /MT /DFFX_READER_TEST /Fe:settings_defaults_fixture.exe "%TEST_SRC%settings_defaults_fixture.cpp" "%TEST_SRC%..\settings.cpp" /link user32.lib
if not "%errorlevel%"=="0" goto settingsdefaultsfailed
settings_defaults_fixture.exe
if not "%errorlevel%"=="0" goto settingsdefaultsfailed
popd
goto success
:settingsdefaultsfailed
popd
goto failed
:failed
popd
exit /b 1
:utility_fixtures
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_READER_TEST /DFFX_DEV_UTILITIES %~1 /Fe:utility_fixture.exe "%TEST_SRC%utility_fixture.cpp" "%TEST_SRC%..\utilities.cpp" "%TEST_SRC%..\dev_pipe.cpp" "%TEST_SRC%..\puzzle_jump.cpp" "%TEST_SRC%..\utility_dev_commands.cpp" "%TEST_SRC%..\utility_context.cpp" "%TEST_SRC%..\utility_memory.cpp" "%TEST_SRC%..\utility_scripts.cpp" "%TEST_SRC%..\gagazet.cpp" "%TEST_SRC%..\utility_trials.cpp" "%TEST_SRC%..\utility_warps.cpp" "%TEST_SRC%..\navigation_targets.cpp" "%TEST_SRC%..\puzzle_solver.cpp" "%TEST_SRC%..\zanarkand_patterns.cpp" "%TEST_SRC%..\via_purifico.cpp" "%TEST_SRC%..\puzzle_completion.cpp" "%TEST_SRC%..\puzzle_guide.cpp" "%TEST_SRC%..\puzzle_guide_owned.cpp" "%TEST_SRC%..\bevelle_rail_plan.cpp" "%TEST_SRC%..\puzzle_tiles.cpp" "%TEST_SRC%..\nav_interactions.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp" "%TEST_SRC%..\pedestal_state.cpp" "%TEST_SRC%..\pedestal_rules.cpp" "%TEST_SRC%..\owned_retirement.cpp" "%TEST_SRC%..\utility_text.cpp" /link user32.lib advapi32.lib
if not "%errorlevel%"=="0" exit /b 1
utility_fixture.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /W4 /EHa /std:c++17 /MT /DFFX_READER_TEST %~1 /Fe:release_utility_fixture.exe "%TEST_SRC%utility_fixture.cpp" "%TEST_SRC%..\utilities.cpp" "%TEST_SRC%..\dev_pipe.cpp" "%TEST_SRC%..\puzzle_jump.cpp" "%TEST_SRC%..\utility_dev_commands.cpp" "%TEST_SRC%..\utility_context.cpp" "%TEST_SRC%..\utility_memory.cpp" "%TEST_SRC%..\utility_scripts.cpp" "%TEST_SRC%..\gagazet.cpp" "%TEST_SRC%..\utility_trials.cpp" "%TEST_SRC%..\utility_warps.cpp" "%TEST_SRC%..\navigation_targets.cpp" "%TEST_SRC%..\puzzle_solver.cpp" "%TEST_SRC%..\zanarkand_patterns.cpp" "%TEST_SRC%..\via_purifico.cpp" "%TEST_SRC%..\puzzle_completion.cpp" "%TEST_SRC%..\puzzle_guide.cpp" "%TEST_SRC%..\puzzle_guide_owned.cpp" "%TEST_SRC%..\bevelle_rail_plan.cpp" "%TEST_SRC%..\puzzle_tiles.cpp" "%TEST_SRC%..\nav_interactions.cpp" "%TEST_SRC%..\nav_geometry.cpp" "%TEST_SRC%..\nav_zones.cpp" "%TEST_SRC%..\pedestal_state.cpp" "%TEST_SRC%..\pedestal_rules.cpp" "%TEST_SRC%..\owned_retirement.cpp" "%TEST_SRC%..\utility_text.cpp" /link user32.lib advapi32.lib
if not "%errorlevel%"=="0" exit /b 1
release_utility_fixture.exe
exit /b %errorlevel%
