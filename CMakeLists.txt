cmake_minimum_required(VERSION 3.10)
project(NL2SQLAgent CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Source files (All these files now exist)
set(SOURCE_FILES
    src/main.cpp
    src/DatabaseManager.cpp
    src/LLMClient.cpp
    src/PromptBuilder.cpp
    src/NL2SQLAgent.cpp
)

# 1. Find standard vcpkg dependencies
find_package(CURL REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(OpenSSL REQUIRED)

# 2. Find MySQL library path manually, using the exact file name found.
# The linker will automatically look for the .lib extension.
find_library(MYSQL_CONNECTOR_LIBRARY NAMES mysqlcppconnx STATIC REQUIRED) # <--- CORRECTED NAME!

# 3. Define the executable
add_executable(nl2sql_agent ${SOURCE_FILES})

# 4. Set include directories for the project and manually for MySQL headers.
target_include_directories(nl2sql_agent
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        C:/Users/Prajwal/vcpkg/installed/x64-windows/include 
        C:/Users/Prajwal/vcpkg/installed/x64-windows/include/cppconn # <--- Crucial line added to fix C1083
)

# 5. Link all libraries to the executable
target_link_libraries(nl2sql_agent
    CURL::libcurl
    nlohmann_json::nlohmann_json
    OpenSSL::SSL
    OpenSSL::Crypto
    ${MYSQL_CONNECTOR_LIBRARY} # <--- Linking the manually found library path/file
)