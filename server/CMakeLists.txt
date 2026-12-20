cmake_minimum_required(VERSION 3.15)

project(crypto_course LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 11)


set(BOOST_ROOT_DIR "D:/boost_1_92_0" CACHE PATH "Boost root")
if(NOT EXISTS "${BOOST_ROOT_DIR}/boost/multiprecision/cpp_int.hpp")
    message(FATAL_ERROR "Boost not found at ${BOOST_ROOT_DIR}")
endif()

set(THIRD_PARTY     "${CMAKE_SOURCE_DIR}/third_party")
set(SQLITE_DIR      "${THIRD_PARTY}/sqlite3")
set(NLOHMANN_DIR    "${THIRD_PARTY}/nlohmann")
set(RABBITMQ_ROOT   "${THIRD_PARTY}/rabbitmq-c")

if(NOT EXISTS "${SQLITE_DIR}/sqlite3.c")
    message(FATAL_ERROR "sqlite3.c not found at ${SQLITE_DIR}")
endif()
if(NOT EXISTS "${RABBITMQ_ROOT}/include/rabbitmq-c/amqp.h")
    message(FATAL_ERROR "rabbitmq-c headers not found at ${RABBITMQ_ROOT}/include/rabbitmq-c")
endif()


file(GLOB RABBITMQ_LIB_CANDIDATES
    "${RABBITMQ_ROOT}/build/librabbitmq/liblibrabbitmq*.a"
)
if(RABBITMQ_LIB_CANDIDATES)
    list(GET RABBITMQ_LIB_CANDIDATES 0 RABBITMQ_LIB)
else()
    message(FATAL_ERROR
        "librabbitmq*.a not found in ${RABBITMQ_ROOT}/build/librabbitmq. "
        "Build rabbitmq-c first.")
endif()

message(STATUS "rabbitmq-c library: ${RABBITMQ_LIB}")

include_directories(
    "${CMAKE_SOURCE_DIR}/include"
    "${CMAKE_SOURCE_DIR}/include/server"
    "${CMAKE_SOURCE_DIR}/include/mars"
    "${CMAKE_SOURCE_DIR}/include/twofish"
    "${CMAKE_SOURCE_DIR}/include/dh"
    "${SQLITE_DIR}"
    "${THIRD_PARTY}"
    "${RABBITMQ_ROOT}/include"
    "${RABBITMQ_ROOT}/include/rabbitmq-c"
    "${RABBITMQ_ROOT}/build/include"
    "${RABBITMQ_ROOT}/build/librabbitmq"
    "${BOOST_ROOT_DIR}"
)

add_library(sqlite3 STATIC "${SQLITE_DIR}/sqlite3.c")
target_include_directories(sqlite3 PUBLIC "${SQLITE_DIR}")
target_compile_definitions(sqlite3 PRIVATE
    SQLITE_THREADSAFE=1
    SQLITE_OMIT_LOAD_EXTENSION
)
target_compile_options(sqlite3 PRIVATE
    -Os
    -ffunction-sections
    -fdata-sections
    -Wno-unused-parameter
    -Wno-array-bounds
)

file(GLOB SRC_FILES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/server/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/mars/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/twofish/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/dh/*.cpp"
    "${CMAKE_SOURCE_DIR}/main_server.cpp"
)

add_executable(crypto_course ${SRC_FILES})

target_link_libraries(crypto_course PRIVATE
    sqlite3
    "${RABBITMQ_LIB}"
)

target_compile_definitions(crypto_course PRIVATE AMQP_STATIC)

if(WIN32)
    target_link_libraries(crypto_course PRIVATE
        ws2_32
        mswsock
    )
endif()

if(MSVC)
    target_compile_options(crypto_course PRIVATE /W4 /O2 /utf-8)
else()
    target_compile_options(crypto_course PRIVATE
        -Wall -Wextra -O2
        -Wno-unused-parameter
        -finput-charset=UTF-8 -fexec-charset=UTF-8
    )
endif()

if(MINGW OR CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(crypto_course PRIVATE -Wl,--gc-sections)
endif()


set_target_properties(crypto_course PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)