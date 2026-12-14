# Installer plugin that adds a "Repair or remove" step to the macOS .pkg when the app is
# already installed, the macOS counterpart of the Windows MSI maintenance screen.

enable_language(OBJC)

set(MAINTENANCE_PANE_APP_PATH "/Applications/${APPLICATION_NAME}.app")

configure_file(Info.plist.in ${CMAKE_CURRENT_BINARY_DIR}/Info.plist @ONLY)
configure_file(uninstall.sh.cmake ${CMAKE_CURRENT_BINARY_DIR}/uninstall.sh @ONLY)

add_library(MaintenancePane MODULE MaintenancePane.m ${CMAKE_CURRENT_BINARY_DIR}/uninstall.sh)
set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/uninstall.sh PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

set_target_properties(MaintenancePane PROPERTIES
    BUNDLE TRUE
    BUNDLE_EXTENSION bundle
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_BINARY_DIR}/Info.plist
    # Installer.app runs natively on both architectures, whatever the app itself is built for.
    OSX_ARCHITECTURES "arm64;x86_64"
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
target_compile_options(MaintenancePane PRIVATE -fobjc-arc)
target_link_libraries(MaintenancePane PRIVATE "-framework Cocoa" "-framework InstallerPlugins")
