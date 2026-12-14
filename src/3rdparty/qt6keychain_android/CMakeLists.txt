add_library(qt6keychain_android STATIC
    qt6keychain/keychain.h
    qt6keychain/keychain.cpp
)

set_target_properties(qt6keychain_android PROPERTIES AUTOMOC ON)

target_include_directories(qt6keychain_android PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(qt6keychain_android PUBLIC Qt::Core)

add_library(Qt6Keychain::Qt6Keychain ALIAS qt6keychain_android)
