if(APPLE)
    # traverse into osx subdirectory to install and patch the create-pack script
    add_subdirectory(osx)
elseif(WIN32)
    # MSI package scripts, helper DLL and migration tools
    add_subdirectory(win)
elseif(UNIX AND BUILD_LINUX_INSTALLER)
    add_subdirectory(linux/qtifw)
endif()
