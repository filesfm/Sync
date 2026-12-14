set(QTIFW_PACKAGE_ID "${APPLICATION_REV_DOMAIN}")
set(QTIFW_TARGET_DIR "/opt/${APPLICATION_EXECUTABLE}")
set(QTIFW_ICON_PATH "${QTIFW_TARGET_DIR}/share/icons/hicolor/256x256/apps/${APPLICATION_ICON_NAME}.png")
string(TIMESTAMP QTIFW_RELEASE_DATE "%Y-%m-%d")

configure_file(config.xml.in ${CMAKE_CURRENT_BINARY_DIR}/config.xml @ONLY)
configure_file(controlscript.qs.in ${CMAKE_CURRENT_BINARY_DIR}/controlscript.qs @ONLY)
configure_file(app.desktop.in ${CMAKE_CURRENT_BINARY_DIR}/${LINUX_APPLICATION_ID}.desktop @ONLY)
configure_file(repair.sh.in ${CMAKE_CURRENT_BINARY_DIR}/repair.sh @ONLY)
configure_file(remove.sh.in ${CMAKE_CURRENT_BINARY_DIR}/remove.sh @ONLY)
configure_file(integrate.sh.in ${CMAKE_CURRENT_BINARY_DIR}/integrate.sh @ONLY)
configure_file(packages/package.xml.in ${CMAKE_CURRENT_BINARY_DIR}/package.xml @ONLY)
configure_file(packages/installscript.qs.in ${CMAKE_CURRENT_BINARY_DIR}/installscript.qs @ONLY)
configure_file(create_linux_installer.sh.cmake ${CMAKE_CURRENT_BINARY_DIR}/create_linux_installer.sh @ONLY)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/config.xml
              ${CMAKE_CURRENT_BINARY_DIR}/controlscript.qs
    DESTINATION ${CMAKE_INSTALL_DATADIR}/qtifw-linux)

install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/create_linux_installer.sh
    DESTINATION ${CMAKE_INSTALL_DATADIR}/qtifw-linux)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/package.xml
              ${CMAKE_CURRENT_BINARY_DIR}/installscript.qs
              ${CMAKE_SOURCE_DIR}/COPYING
    DESTINATION ${CMAKE_INSTALL_DATADIR}/qtifw-linux/packages/${QTIFW_PACKAGE_ID}/meta)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${LINUX_APPLICATION_ID}.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/qtifw-linux/packages/${QTIFW_PACKAGE_ID}/data/extra/applications)

install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/repair.sh
                  ${CMAKE_CURRENT_BINARY_DIR}/remove.sh
                  ${CMAKE_CURRENT_BINARY_DIR}/integrate.sh
    DESTINATION ${CMAKE_INSTALL_DATADIR}/qtifw-linux/packages/${QTIFW_PACKAGE_ID}/data/libexec)
