qt_add_executable(fidan-protect
    main.cpp
    ProtectModel.cpp
    ProtectModel.h
    ${PROJECT_SOURCE_DIR}/src/common/AppStyle.h
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.cpp
    ${PROJECT_SOURCE_DIR}/src/common/ThemeIconProvider.h
)

qt_add_qml_module(fidan-protect
    URI Fidan.Protect
    VERSION 1.0
    QML_FILES qml/Protect.qml
)

target_link_libraries(fidan-protect PRIVATE
    Qt6::Core Qt6::Concurrent Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
)

install(TARGETS fidan-protect RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(PROGRAMS protect-helper DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}/fidan)
install(FILES ${PROJECT_SOURCE_DIR}/data/polkit/org.fidan.protect.policy
    DESTINATION ${CMAKE_INSTALL_DATADIR}/polkit-1/actions)
install(FILES ${PROJECT_SOURCE_DIR}/data/applications/org.fidan.Protect.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES ${PROJECT_SOURCE_DIR}/data/icons/org.fidan.Protect.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
