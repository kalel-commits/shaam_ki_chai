cmake_minimum_required(VERSION 3.20)
project(NL2SQLAgent CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Optionally honor VCPKG_ROOT if user has vcpkg installed but not auto-detected
if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE FILEPATH "Vcpkg toolchain file")
endif()

# Source files
set(SOURCE_FILES
    src/main.cpp
    src/DatabaseManager.cpp
    src/LocalModelClient.cpp
    src/T5ServerClient.cpp
    src/PromptBuilder.cpp
    src/NL2SQLAgent.cpp
)

# Dependencies (prefer CONFIG packages from vcpkg)
find_package(CURL CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)

# MySQL Connector/C++ (prefer modern target, fallback to manual library if not found)
find_package(MySQLConnectorCpp CONFIG QUIET)

# Executable
add_executable(nl2sql_agent ${SOURCE_FILES})

# Includes
target_include_directories(nl2sql_agent
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link libraries (branch on availability of MySQL::mysqlx)
if (TARGET MySQL::mysqlx)
    target_link_libraries(nl2sql_agent
        PRIVATE
            CURL::libcurl
            nlohmann_json::nlohmann_json
            OpenSSL::SSL
            OpenSSL::Crypto
            MySQL::mysqlx
    )
else()
    message(WARNING "MySQL::mysqlx target not found via find_package. Falling back to manual find_library for mysqlcppconnx.")
    find_library(MYSQL_CONNECTOR_LIBRARY NAMES mysqlcppconnx mysqlcppconn8 REQUIRED)
    target_link_libraries(nl2sql_agent
        PRIVATE
            CURL::libcurl
            nlohmann_json::nlohmann_json
            OpenSSL::SSL
            OpenSSL::Crypto
            ${MYSQL_CONNECTOR_LIBRARY}
    )
endif()

# Output dirs (nice for VS/CMakes)
set_target_properties(nl2sql_agent PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/$<CONFIG>
)