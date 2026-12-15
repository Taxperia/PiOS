qt_add_executable(fidan-unit-tests
    tst_core.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/ProductInfo.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/ProductInfo.h
    ${PROJECT_SOURCE_DIR}/src/shell/SystemMonitor.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/SystemMonitor.h
    ${PROJECT_SOURCE_DIR}/src/shell/NotificationService.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/NotificationService.h
    ${PROJECT_SOURCE_DIR}/src/shell/ShellController.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/ShellController.h
    ${PROJECT_SOURCE_DIR}/src/shell/AppModel.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/AppModel.h
    ${PROJECT_SOURCE_DIR}/src/shell/DesktopModel.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/DesktopModel.h
    ${PROJECT_SOURCE_DIR}/src/store/StoreModel.cpp
    ${PROJECT_SOURCE_DIR}/src/store/StoreModel.h
    ${PROJECT_SOURCE_DIR}/src/taskmanager/ProcessModel.cpp
    ${PROJECT_SOURCE_DIR}/src/taskmanager/ProcessModel.h
    ${PROJECT_SOURCE_DIR}/src/files/FilesModel.cpp
    ${PROJECT_SOURCE_DIR}/src/files/FilesModel.h
)
target_include_directories(fidan-unit-tests PRIVATE
    ${PROJECT_SOURCE_DIR}/src/shell
    ${PROJECT_SOURCE_DIR}/src/store
    ${PROJECT_SOURCE_DIR}/src/taskmanager
    ${PROJECT_SOURCE_DIR}/src/files
)
target_compile_definitions(fidan-unit-tests PRIVATE
    FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
    FIDAN_VERSION="${PROJECT_VERSION}"
)
target_link_libraries(fidan-unit-tests PRIVATE Qt6::Concurrent Qt6::Core Qt6::Gui Qt6::DBus Qt6::Test)
add_test(NAME fidan-unit-tests COMMAND fidan-unit-tests)
set_tests_properties(fidan-unit-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;FIDAN_STORE_CATALOG=${PROJECT_SOURCE_DIR}/data/store/catalog.json")

qt_add_executable(fidan-files-ui-tests
    tst_files_ui.cpp
    ${PROJECT_SOURCE_DIR}/src/files/FilesModel.cpp
    ${PROJECT_SOURCE_DIR}/src/files/FilesModel.h
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.cpp
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.h
)
target_include_directories(fidan-files-ui-tests PRIVATE
    ${PROJECT_SOURCE_DIR}/src/files ${PROJECT_SOURCE_DIR}/src/common
)
target_compile_definitions(fidan-files-ui-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(fidan-files-ui-tests PRIVATE
    Qt6::Concurrent Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test
)
add_test(NAME fidan-files-ui-tests COMMAND fidan-files-ui-tests)
set_tests_properties(fidan-files-ui-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")


target_sources(fidan-files-ui-tests PRIVATE ${PROJECT_SOURCE_DIR}/src/common/AppStyle.h)

qt_add_executable(fidan-photos-display-tests
    tst_photos_display.cpp
    ${PROJECT_SOURCE_DIR}/src/photos/PhotoModel.cpp
    ${PROJECT_SOURCE_DIR}/src/photos/PhotoModel.h
    ${PROJECT_SOURCE_DIR}/src/settings/DisplayController.cpp
    ${PROJECT_SOURCE_DIR}/src/settings/DisplayController.h
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.cpp
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.h
    ${PROJECT_SOURCE_DIR}/src/common/AppStyle.h
)
target_include_directories(fidan-photos-display-tests PRIVATE
    ${PROJECT_SOURCE_DIR}/src/photos ${PROJECT_SOURCE_DIR}/src/settings ${PROJECT_SOURCE_DIR}/src/common)
target_compile_definitions(fidan-photos-display-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(fidan-photos-display-tests PRIVATE
    Qt6::Concurrent Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME fidan-photos-display-tests COMMAND fidan-photos-display-tests)
set_tests_properties(fidan-photos-display-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

find_program(FIDAN_PYTHON python3 REQUIRED)
qt_add_executable(fidan-icon-tests tst_icons.cpp
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.cpp
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.h
    ${PROJECT_SOURCE_DIR}/src/shell/DesktopModel.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/DesktopModel.h
    ${PROJECT_SOURCE_DIR}/src/files/FilesModel.cpp
    ${PROJECT_SOURCE_DIR}/src/files/FilesModel.h)
target_include_directories(fidan-icon-tests PRIVATE ${PROJECT_SOURCE_DIR}/src/common ${PROJECT_SOURCE_DIR}/src/shell ${PROJECT_SOURCE_DIR}/src/files)
target_compile_definitions(fidan-icon-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(fidan-icon-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Concurrent Qt6::Qml Qt6::Quick Qt6::Test)
add_test(NAME fidan-icon-tests COMMAND fidan-icon-tests)
set_tests_properties(fidan-icon-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
qt_add_executable(fidan-utilities-tests tst_utilities.cpp
    ${PROJECT_SOURCE_DIR}/src/apps/UtilityModels.cpp
    ${PROJECT_SOURCE_DIR}/src/apps/UtilityModels.h
    ${PROJECT_SOURCE_DIR}/src/common/AppStyle.h
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.cpp
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.h)
target_include_directories(fidan-utilities-tests PRIVATE ${PROJECT_SOURCE_DIR}/src/apps ${PROJECT_SOURCE_DIR}/src/common)
target_compile_definitions(fidan-utilities-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(fidan-utilities-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Pdf Qt6::Test)
add_test(NAME fidan-utilities-tests COMMAND fidan-utilities-tests)
set_tests_properties(fidan-utilities-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
add_test(NAME fidan-qml-dependency-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_qml_dependencies.py)
add_test(NAME fidan-display-restore-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_display_restore.py)
add_test(NAME fidan-input-preferences-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_input_preferences.py)

qt_add_executable(fidan-settings-tests
    tst_settings.cpp
    ${PROJECT_SOURCE_DIR}/src/settings/SettingsData.cpp
    ${PROJECT_SOURCE_DIR}/src/settings/SettingsData.h
    ${PROJECT_SOURCE_DIR}/src/settings/DisplayController.cpp
    ${PROJECT_SOURCE_DIR}/src/settings/DisplayController.h
    ${PROJECT_SOURCE_DIR}/src/settings/UpdateController.cpp
    ${PROJECT_SOURCE_DIR}/src/settings/UpdateController.h
    ${PROJECT_SOURCE_DIR}/src/shell/ShellController.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/ShellController.h
    ${PROJECT_SOURCE_DIR}/src/shell/ProductInfo.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/ProductInfo.h
    ${PROJECT_SOURCE_DIR}/src/shell/SystemMonitor.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/SystemMonitor.h
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.cpp
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.h)
target_include_directories(fidan-settings-tests PRIVATE ${PROJECT_SOURCE_DIR}/src/settings ${PROJECT_SOURCE_DIR}/src/shell ${PROJECT_SOURCE_DIR}/src/common)
target_compile_definitions(fidan-settings-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}" FIDAN_VERSION="${PROJECT_VERSION}")
target_link_libraries(fidan-settings-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus Qt6::Test)
add_test(NAME fidan-settings-tests COMMAND fidan-settings-tests)
set_tests_properties(fidan-settings-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
add_test(NAME fidan-lock-preferences-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_lock_preferences.py)
add_test(NAME fidan-night-light-security-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_night_light_security.py)
add_test(NAME fidan-updater-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_updater.py)
add_test(NAME fidan-remote-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_remote.py)
add_test(NAME fidan-connection-repair-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_connection_repair.py)
add_test(NAME fidan-setup-session-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_setup_session.py)
add_test(NAME fidan-remote-output-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_remote_output.py)
add_test(NAME fidan-setup-preferences-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_setup_preferences.py)
add_test(NAME fidan-image-tools-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_image_tools.py)
add_test(NAME fidan-setup-repair-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_setup_repair.py)

qt_add_executable(fidan-store-ui-tests
    tst_store_ui.cpp
    ${PROJECT_SOURCE_DIR}/src/store/StoreModel.cpp
    ${PROJECT_SOURCE_DIR}/src/store/StoreModel.h
    ${PROJECT_SOURCE_DIR}/src/common/AppStyle.h
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.cpp
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.h)
target_include_directories(fidan-store-ui-tests PRIVATE ${PROJECT_SOURCE_DIR}/src/store ${PROJECT_SOURCE_DIR}/src/common)
target_compile_definitions(fidan-store-ui-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(fidan-store-ui-tests PRIVATE Qt6::Concurrent Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME fidan-store-ui-tests COMMAND fidan-store-ui-tests)
set_tests_properties(fidan-store-ui-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
add_test(NAME fidan-store-service-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_store_service.py)

qt_add_executable(fidan-taskmanager-ui-tests
    tst_taskmanager_ui.cpp
    ${PROJECT_SOURCE_DIR}/src/taskmanager/ProcessModel.cpp
    ${PROJECT_SOURCE_DIR}/src/taskmanager/ProcessModel.h
    ${PROJECT_SOURCE_DIR}/src/common/AppStyle.h
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.cpp
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.h)
target_include_directories(fidan-taskmanager-ui-tests PRIVATE ${PROJECT_SOURCE_DIR}/src/taskmanager ${PROJECT_SOURCE_DIR}/src/common)
target_compile_definitions(fidan-taskmanager-ui-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(fidan-taskmanager-ui-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME fidan-taskmanager-ui-tests COMMAND fidan-taskmanager-ui-tests)
set_tests_properties(fidan-taskmanager-ui-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

qt_add_executable(fidan-protect-tests
    tst_protect.cpp
    ${PROJECT_SOURCE_DIR}/src/protect/ProtectModel.cpp
    ${PROJECT_SOURCE_DIR}/src/protect/ProtectModel.h
    ${PROJECT_SOURCE_DIR}/src/common/AppStyle.h
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.cpp
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.h)
target_include_directories(fidan-protect-tests PRIVATE ${PROJECT_SOURCE_DIR}/src/protect ${PROJECT_SOURCE_DIR}/src/common)
target_compile_definitions(fidan-protect-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(fidan-protect-tests PRIVATE Qt6::Concurrent Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME fidan-protect-tests COMMAND fidan-protect-tests)
set_tests_properties(fidan-protect-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
add_test(NAME fidan-protect-helper-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_protect_helper.py)

add_test(NAME fidan-nested-launcher-security-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_nested_launcher.py)

qt_add_executable(fidan-desktop-ui-tests
    tst_desktop_ui.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/DesktopModel.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/DesktopModel.h
    ${PROJECT_SOURCE_DIR}/src/files/FilesModel.cpp
    ${PROJECT_SOURCE_DIR}/src/files/FilesModel.h
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.cpp
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.h)
target_include_directories(fidan-desktop-ui-tests PRIVATE ${PROJECT_SOURCE_DIR}/src/shell ${PROJECT_SOURCE_DIR}/src/files ${PROJECT_SOURCE_DIR}/src/common)
target_compile_definitions(fidan-desktop-ui-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(fidan-desktop-ui-tests PRIVATE Qt6::Concurrent Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test)
add_test(NAME fidan-desktop-ui-tests COMMAND fidan-desktop-ui-tests)
set_tests_properties(fidan-desktop-ui-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

qt_add_executable(fidan-launcher-ui-tests tst_launcher_ui.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/AppModel.cpp ${PROJECT_SOURCE_DIR}/src/shell/AppModel.h
    ${PROJECT_SOURCE_DIR}/src/shell/ShellController.cpp ${PROJECT_SOURCE_DIR}/src/shell/ShellController.h
    ${PROJECT_SOURCE_DIR}/src/shell/NotificationService.cpp ${PROJECT_SOURCE_DIR}/src/shell/NotificationService.h
    ${PROJECT_SOURCE_DIR}/src/shell/DesktopModel.cpp ${PROJECT_SOURCE_DIR}/src/shell/DesktopModel.h
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.cpp ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.h)
target_include_directories(fidan-launcher-ui-tests PRIVATE ${PROJECT_SOURCE_DIR}/src/shell ${PROJECT_SOURCE_DIR}/src/common)
target_compile_definitions(fidan-launcher-ui-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(fidan-launcher-ui-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus Qt6::Test)
add_test(NAME fidan-launcher-ui-tests COMMAND fidan-launcher-ui-tests)
set_tests_properties(fidan-launcher-ui-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

target_sources(fidan-settings-tests PRIVATE ${PROJECT_SOURCE_DIR}/src/settings/DesktopSettings.cpp ${PROJECT_SOURCE_DIR}/src/settings/DesktopSettings.h)

qt_add_executable(fidan-firstboot-tests tst_firstboot.cpp
    ${PROJECT_SOURCE_DIR}/src/firstboot/FirstBootService.cpp ${PROJECT_SOURCE_DIR}/src/firstboot/FirstBootService.h
    ${PROJECT_SOURCE_DIR}/src/firstboot/FirstBootClient.cpp ${PROJECT_SOURCE_DIR}/src/firstboot/FirstBootClient.h)
target_include_directories(fidan-firstboot-tests PRIVATE ${PROJECT_SOURCE_DIR}/src/firstboot)
target_compile_definitions(fidan-firstboot-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(fidan-firstboot-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus Qt6::Test)
add_test(NAME fidan-firstboot-tests COMMAND dbus-run-session -- $<TARGET_FILE:fidan-firstboot-tests>)
set_tests_properties(fidan-firstboot-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

qt_add_executable(fidan-greeter-tests tst_greeter.cpp
    ${PROJECT_SOURCE_DIR}/src/greeter/GreeterController.cpp ${PROJECT_SOURCE_DIR}/src/greeter/GreeterController.h)
target_compile_definitions(fidan-greeter-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(fidan-greeter-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::Test)
add_test(NAME fidan-greeter-tests COMMAND fidan-greeter-tests)
set_tests_properties(fidan-greeter-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
target_link_libraries(fidan-settings-tests PRIVATE Qt6::Concurrent Qt6::Network)

qt_add_executable(fidan-desktop-services-tests tst_desktop_services.cpp
    ${PROJECT_SOURCE_DIR}/src/shell/DesktopServices.cpp ${PROJECT_SOURCE_DIR}/src/shell/DesktopServices.h
    ${PROJECT_SOURCE_DIR}/src/shell/ShellController.cpp ${PROJECT_SOURCE_DIR}/src/shell/ShellController.h
    ${PROJECT_SOURCE_DIR}/src/shell/NotificationService.cpp ${PROJECT_SOURCE_DIR}/src/shell/NotificationService.h
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.cpp ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.h)
target_include_directories(fidan-desktop-services-tests PRIVATE ${PROJECT_SOURCE_DIR}/src/shell)
target_compile_definitions(fidan-desktop-services-tests PRIVATE FIDAN_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(fidan-desktop-services-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus Qt6::Test)
add_test(NAME fidan-desktop-services-tests COMMAND dbus-run-session -- $<TARGET_FILE:fidan-desktop-services-tests>)
set_tests_properties(fidan-desktop-services-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
add_test(NAME fidan-screenshot-tests COMMAND ${FIDAN_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_screenshot.py)
