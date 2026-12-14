add_library(sqlite3_android STATIC sqlite3.c sqlite3.h)

target_compile_definitions(sqlite3_android PRIVATE
    SQLITE_THREADSAFE=1
    SQLITE_ENABLE_FTS3
    SQLITE_ENABLE_FTS5
    SQLITE_ENABLE_RTREE
)

target_include_directories(sqlite3_android PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_library(SQLite::SQLite3 ALIAS sqlite3_android)
