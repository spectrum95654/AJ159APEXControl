cmake_minimum_required(VERSION 3.21)
project(AjazzControl VERSION 0.2.15 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
configure_file(cmake/Version.h.in generated/Version.h @ONLY)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/version.txt" "${PROJECT_VERSION}\n")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_library(ajazzcontrol_protocol STATIC
    src/core/backup/ProfileRead.cpp
    src/core/backup/ProfileRestore.cpp
    src/core/backup/ProfileSerialization.cpp
    src/core/backup/ProfileValidation.cpp
    src/core/decode/DecodeFields.cpp
    src/core/decode/DecodeReports.cpp
    src/core/macro/MacroCodec.cpp
    src/core/macro/MacroPackets.cpp
    src/core/protocol/Validation.cpp
    src/core/protocol/apply/ButtonCommit.cpp
    src/core/protocol/apply/ConfigCommit.cpp
    src/core/protocol/apply/DpiCommit.cpp
    src/core/protocol/apply/Setters.cpp
    src/core/protocol/device/DeviceCommands.cpp
    src/core/protocol/device/Identity.cpp
    src/core/protocol/device/MacroTransfer.cpp
    src/core/protocol/packets/Bluetooth.cpp
    src/core/protocol/packets/Framing.cpp
    src/core/protocol/packets/Responses.cpp
    src/core/protocol/read/ProtocolReads.cpp
    src/core/protocol/read/Transport.cpp
    src/core/protocol/writes/ButtonWrites.cpp
    src/core/protocol/writes/DpiTableWrites.cpp
    src/core/protocol/writes/DpiWrites.cpp
    src/core/protocol/writes/RateWrites.cpp
    src/core/protocol/writes/SettingWrites.cpp
    src/core/reset/FactoryDefaults.cpp
    src/core/reset/FactorySequence.cpp
    src/core/reset/ResetCommands.cpp
    src/core/tft/GifEncoder.cpp
    src/core/tft/TftPackets.cpp
    src/core/tft/TftUpload.cpp)
target_include_directories(ajazzcontrol_protocol PUBLIC include)
if(MSVC)
  target_compile_options(ajazzcontrol_protocol PRIVATE /W4 /utf-8)
endif()
include(CTest)
if(BUILD_TESTING)
  add_executable(protocol_tests tests/ProtocolTests.cpp)
  target_link_libraries(protocol_tests PRIVATE ajazzcontrol_protocol)
  if(MSVC)
    target_compile_options(protocol_tests PRIVATE /W4 /utf-8)
  endif()
  add_test(NAME protocol_tests COMMAND protocol_tests)
  add_executable(button_editor_tests tests/ButtonEditorTests.cpp)
  target_link_libraries(button_editor_tests PRIVATE ajazzcontrol_protocol)
  if(MSVC)
    target_compile_options(button_editor_tests PRIVATE /W4 /utf-8)
  endif()
  add_test(NAME button_editor_tests COMMAND button_editor_tests)
endif()
if(WIN32)
  if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT CMAKE_GENERATOR_PLATFORM STREQUAL "x64")
    message(FATAL_ERROR "Use MSVC with the Visual Studio generator and -A x64.")
  endif()
  enable_language(RC)
  # GitHub Actions checks out main; local builds may point to an extracted copy.
  set(GDI_ENGINE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/GDIEngine" CACHE PATH "Path to GDIEngine main checkout")
  if(NOT EXISTS "${GDI_ENGINE_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "GDIEngine missing. Clone https://github.com/spectrum95654/GDIEngine (main) into external/GDIEngine, or set GDI_ENGINE_SOURCE_DIR.")
  endif()
  set(GDI_ENGINE_BUILD_STUDIO OFF CACHE BOOL "" FORCE)
  set(GDI_ENGINE_TESTS OFF CACHE BOOL "" FORCE)
  set(GDI_ENGINE_MODULES "window;action_buttons;controls;input;list_icons;scrollbar;dialog;color_picker;grid;popup;toast;widgets;predator_icons" CACHE STRING "" FORCE)
  add_subdirectory("${GDI_ENGINE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/GDIEngine" EXCLUDE_FROM_ALL)
  get_target_property(_engine_type GDIEngine TYPE)
  if(NOT _engine_type STREQUAL "STATIC_LIBRARY")
    message(FATAL_ERROR "GDIEngine must be a static library")
  endif()
  set_property(SOURCE res/AjazzControl.rc APPEND PROPERTY OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/res/AjazzControl.ico")
  add_executable(AjazzControl WIN32 res/AjazzControl.rc
    src/app/automation/TaskQuery.cpp
    src/app/automation/TaskRegistration.cpp
    src/app/automation/TaskRemoval.cpp
    src/app/automation/TaskSecurity.cpp
    src/app/commands/AppActions.cpp
    src/app/commands/DiagnosticText.cpp
    src/app/commands/Execute.cpp
    src/app/window/handlers/Commands.cpp
    src/app/window/Gui.cpp
    src/app/window/layout/Theme.cpp
    src/app/window/handlers/CommandHandlers.cpp
    src/app/window/handlers/CreditsPanel.cpp
    src/app/window/handlers/PaintHandlers.cpp
    src/app/window/handlers/StartupHandlers.cpp
    src/app/window/handlers/StatusHandlers.cpp
    src/app/window/WindowProc.cpp
    src/app/window/layout/Branding.cpp
    src/app/window/layout/Controls.cpp
    src/app/window/layout/MainLayout.cpp
    src/app/window/layout/Pages.cpp
    src/app/main.cpp
    src/app/window/status/DeviceRefresh.cpp
    src/app/window/status/MetricsPanel.cpp
    src/app/window/status/StatusLabels.cpp
    src/device/DeviceManager.cpp
    src/device/hid/HidEnumeration.cpp
    src/device/hid/HidProperties.cpp
    src/device/hid/HidTransport.cpp
    src/device/hid/OperationLock.cpp
    src/ui/common/DialogValues.cpp
    src/ui/common/FileDialogs.cpp
    src/ui/common/KeyMap.cpp
    src/ui/macro/MacroDialog.cpp
    src/ui/macro/actions/MacroActions.cpp
    src/ui/macro/MacroPage.cpp
    src/ui/macro/grid/MacroGridCreate.cpp
    src/ui/macro/grid/MacroGridData.cpp
    src/ui/macro/grid/MacroGridEdit.cpp
    src/ui/macro/record/RecordDialog.cpp
    src/ui/macro/record/RecordKeys.cpp
    src/ui/macro/text/MacroClipboard.cpp
    src/ui/macro/text/MacroText.cpp
    src/ui/page/EditorPage.cpp
    src/ui/page/PageControls.cpp
    src/ui/page/PageLayout.cpp
    src/ui/page/PageTheme.cpp
    src/ui/page/PopupHeader.cpp
    src/ui/settings/SettingsHelpers.cpp
    src/ui/settings/SettingsPages.cpp
    src/ui/settings/buttons/ActionText.cpp
    src/ui/settings/buttons/ButtonCommands.cpp
    src/ui/settings/buttons/ButtonDialog.cpp
    src/ui/settings/buttons/ButtonDialogCore.cpp
    src/ui/settings/buttons/ButtonLayout.cpp
    src/ui/settings/buttons/ButtonRows.cpp
    src/ui/settings/buttons/ButtonSelection.cpp
    src/ui/settings/buttons/KeyCapture.cpp
    src/ui/settings/buttons/KeyCodes.cpp
    src/ui/settings/buttons/MouseDrawing.cpp
    src/ui/settings/dpi/DpiColor.cpp
    src/ui/settings/dpi/DpiControls.cpp
    src/ui/settings/dpi/DpiActions.cpp
    src/ui/settings/dpi/DpiDialog.cpp
    src/ui/settings/dpi/DpiStorage.cpp
    src/ui/settings/dpi/DpiValues.cpp
    src/ui/settings/general/GeneralDialog.cpp
    src/ui/settings/general/GeneralActions.cpp
    src/ui/settings/profiles/ProfileActions.cpp
    src/ui/settings/general/GeneralFields.cpp
    src/ui/settings/general/GeneralOptions.cpp
    src/ui/settings/general/GeneralSliders.cpp
    src/ui/settings/general/GeneralValues.cpp
    src/ui/settings/profiles/ProfileFiles.cpp
    src/ui/settings/profiles/TargetDialog.cpp
    src/ui/tft/TftDialog.cpp
    src/ui/tft/actions/TftDeviceActions.cpp
    src/ui/tft/actions/TftEditActions.cpp
    src/ui/tft/actions/TftEvents.cpp
    src/ui/tft/actions/TftFileActions.cpp
    src/ui/tft/TftPage.cpp
    src/ui/tft/canvas/TftCanvas.cpp
    src/ui/tft/canvas/TftHistory.cpp
    src/ui/tft/canvas/TftPaint.cpp
    src/ui/tft/files/TftBitmap.cpp
    src/ui/tft/files/TftDesignFile.cpp
    src/ui/tft/files/TftImageImport.cpp
    src/ui/tft/files/TftPngExport.cpp
    src/ui/tft/text/TftText.cpp
    src/ui/tft/text/TftTextDialog.cpp
    src/ui/tft/thumbnails/ThumbDraw.cpp
    src/ui/tft/thumbnails/ThumbEvents.cpp
    src/ui/tft/thumbnails/ThumbScroll.cpp
    src/ui/tft/toolbar/TftToolbar.cpp)
  target_include_directories(AjazzControl PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
  target_link_libraries(AjazzControl PRIVATE ajazzcontrol_protocol GDIEngine hid setupapi cfgmgr32 taskschd ole32 oleaut32 advapi32 shell32 user32 gdi32 gdiplus comdlg32 comctl32 dwmapi uuid)
  gdi_engine_enable_color_picker(AjazzControl)
  target_compile_definitions(AjazzControl PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00)
  target_compile_options(AjazzControl PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4> $<$<COMPILE_LANGUAGE:CXX>:/utf-8> $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CONFIG:Release>>:/Gw>)
  target_link_options(AjazzControl PRIVATE /MANIFESTUAC:level=\'asInvoker\' $<$<CONFIG:Release>:/OPT:REF> $<$<CONFIG:Release>:/OPT:ICF>)
  # Embed the exact executable produced for this configuration, not a second build.
  # The resource is regenerated whenever that executable changes, including
  # incremental builds; a target-order dependency alone is insufficient.
  set(setup_rc "${CMAKE_CURRENT_BINARY_DIR}/setup-$<CONFIG>.rc")
  add_custom_command(OUTPUT "${setup_rc}"
    COMMAND ${CMAKE_COMMAND} "-DAPP=$<TARGET_FILE:AjazzControl>" "-DICON=${CMAKE_CURRENT_SOURCE_DIR}/res/AjazzControl.ico"
            "-DOUT=${setup_rc}" -P "${CMAKE_CURRENT_SOURCE_DIR}/installer/embed.cmake"
    DEPENDS AjazzControl "${CMAKE_CURRENT_SOURCE_DIR}/installer/embed.cmake" "${CMAKE_CURRENT_SOURCE_DIR}/res/AjazzControl.ico"
    VERBATIM)
  add_executable(AjazzControl_Setup WIN32
    installer/setup/setup.cpp
    installer/setup/setup_install.cpp
    installer/setup/setup_system.cpp
    installer/setup/setup_types.cpp
    installer/setup/setup_widgets.cpp
    installer/setup/setup_window.cpp
    installer/SetupVersion.rc
    src/app/automation/TaskQuery.cpp
    src/app/automation/TaskRegistration.cpp
    src/app/automation/TaskRemoval.cpp
    src/app/automation/TaskSecurity.cpp
    "${setup_rc}")
  add_dependencies(AjazzControl_Setup AjazzControl)
  target_include_directories(AjazzControl_Setup PRIVATE include "${CMAKE_CURRENT_BINARY_DIR}/generated")
  target_compile_definitions(AjazzControl_Setup PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00)
  target_compile_options(AjazzControl_Setup PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4> $<$<COMPILE_LANGUAGE:CXX>:/utf-8>)
  target_link_libraries(AjazzControl_Setup PRIVATE GDIEngine taskschd ole32 oleaut32 advapi32 shell32 user32 gdi32 comctl32 dwmapi uuid)
  target_link_options(AjazzControl_Setup PRIVATE /MANIFESTUAC:level=\'requireAdministrator\' $<$<CONFIG:Release>:/OPT:REF> $<$<CONFIG:Release>:/OPT:ICF>)
  include(CheckIPOSupported)
  check_ipo_supported(RESULT ipo OUTPUT ipo_error)
  if(ipo)
    set_property(TARGET AjazzControl ajazzcontrol_protocol PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
  endif()
endif()
