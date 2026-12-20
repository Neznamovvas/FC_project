cmake_minimum_required(VERSION 3.16)

project(crypto_client LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 11)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(QT_ROOT "D:/Qt/6.12.1/mingw_64" CACHE PATH "Qt installation root")
if(NOT EXISTS "${QT_ROOT}/lib/cmake/Qt6/Qt6Config.cmake")
    message(FATAL_ERROR "Qt6 not found at ${QT_ROOT}")
endif()

set(CMAKE_PREFIX_PATH "${QT_ROOT}")
find_package(Qt6 REQUIRED COMPONENTS Widgets Network Sql)

set(SERVER_ROOT  "${CMAKE_SOURCE_DIR}/../server")
set(THIRD_PARTY  "${SERVER_ROOT}/third_party")
set(BOOST_ROOT_DIR "D:/boost_1_92_0" CACHE PATH "Boost root")

if(NOT EXISTS "${BOOST_ROOT_DIR}/boost/multiprecision/cpp_int.hpp")
    message(FATAL_ERROR "Boost not found at ${BOOST_ROOT_DIR}")
endif()

# ---------- SQLite ----------
add_library(sqlite3_client STATIC "${THIRD_PARTY}/sqlite3/sqlite3.c")
target_include_directories(sqlite3_client PUBLIC "${THIRD_PARTY}/sqlite3")
target_compile_definitions(sqlite3_client PRIVATE
    SQLITE_THREADSAFE=1
    SQLITE_OMIT_LOAD_EXTENSION
)
target_compile_options(sqlite3_client PRIVATE
    -Os -ffunction-sections -fdata-sections
    -Wno-unused-parameter -Wno-array-bounds
)

# ---------- клиентские исходники + заголовки (для AUTOMOC) ----------
file(GLOB CLIENT_SRC CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/client/*.cpp"
    "${CMAKE_SOURCE_DIR}/main_client.cpp"
)
file(GLOB CLIENT_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/include/client/*.h"
)

# ---------- крипто-ядро ----------
set(CRYPTO_SRC
    "${SERVER_ROOT}/src/bigint_utils.cpp"
    "${SERVER_ROOT}/src/mod_pow.cpp"
    "${SERVER_ROOT}/src/gcd_euclid.cpp"
    "${SERVER_ROOT}/src/gcd_extended.cpp"
    "${SERVER_ROOT}/src/gcd_binary.cpp"
    "${SERVER_ROOT}/src/jacobi.cpp"
    "${SERVER_ROOT}/src/legendre.cpp"

    "${SERVER_ROOT}/src/mars/mars.cpp"
    "${SERVER_ROOT}/src/mars/mars_key_expander.cpp"
    "${SERVER_ROOT}/src/mars/mars_round.cpp"
    "${SERVER_ROOT}/src/mars/mars_tables.cpp"

    "${SERVER_ROOT}/src/twofish/twofish.cpp"
    "${SERVER_ROOT}/src/twofish/twofish_key_expander.cpp"
    "${SERVER_ROOT}/src/twofish/twofish_round.cpp"
    "${SERVER_ROOT}/src/twofish/twofish_tables.cpp"

    "${SERVER_ROOT}/src/dh/dh_params.cpp"
    "${SERVER_ROOT}/src/dh/dh_service.cpp"

    "${SERVER_ROOT}/src/server/sha256.cpp"
)

add_executable(crypto_client
    ${CLIENT_SRC}
    ${CLIENT_HEADERS}
    ${CRYPTO_SRC}
)

target_include_directories(crypto_client PRIVATE
    "${CMAKE_SOURCE_DIR}/include"
    "${CMAKE_SOURCE_DIR}/include/client"

    "${SERVER_ROOT}/include"
    "${SERVER_ROOT}/include/mars"
    "${SERVER_ROOT}/include/twofish"
    "${SERVER_ROOT}/include/dh"
    "${SERVER_ROOT}/include/server"

    "${THIRD_PARTY}/sqlite3"
    "${THIRD_PARTY}/nlohmann"
    "${THIRD_PARTY}"

    "${BOOST_ROOT_DIR}"
)

target_link_libraries(crypto_client PRIVATE
    Qt6::Widgets
    Qt6::Network
    Qt6::Sql
    sqlite3_client
)

if(WIN32)
    target_link_libraries(crypto_client PRIVATE ws2_32 mswsock)
endif()

target_compile_options(crypto_client PRIVATE
    -Wall -Wextra -O2
    -Wno-unused-parameter
    -finput-charset=UTF-8 -fexec-charset=UTF-8
)

if(MINGW OR CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(crypto_client PRIVATE -Wl,--gc-sections)
endif()

set_target_properties(crypto_client PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)