cmake_minimum_required(VERSION 3.22)
project(GAMEPROJ CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES )
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

set(PROJECT_ROOT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

add_library(project_warnings INTERFACE)
if(MSVC)
    target_compile_options(project_warnings INTERFACE /W4 /permissive-)
else()
    target_compile_options(project_warnings INTERFACE -Wall -Wextra -Wshadow -Wconversion "-fmacro-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}/=") #STRIPS from __FILE__
endif()

option(ENABLE_SANITIZERS "Enable ASan and UBsan" OFF)
if (ENABLE_SANITIZERS)
    if (MSVC)
        message(WARNING "ENABLE_SANITIZERS is not supported with MSVC here; ignoring")
    else()
        target_compile_options(project_warnings INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(project_warnings INTERFACE -fsanitize=address,undefined)
    endif()
endif()

option(BUILD_SERVER "Build the server" ON)
option(BUILD_CLIENT "Build the client" ON)

add_library(common_proto STATIC 
    src/parser.cpp
    src/net.cpp
    src/log.cpp
)
if(MSVC)
  target_compile_options(common_proto PUBLIC /Zc:preprocessor)
endif()
target_include_directories(common_proto PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include/proto)

if (NOT WIN32 AND BUILD_SERVER) 
    add_library(server_lib STATIC
        src/server.cpp
        src/tools.cpp
        src/threadpool.cpp
        src/handlers.cpp
        src/database.cpp
        src/session.cpp
    )

    target_include_directories(server_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(server_lib PRIVATE project_warnings argon2 sqlite3 crypto)
    add_executable(server src/main.cpp)
    target_link_libraries(server_lib PUBLIC common_proto)
    target_link_libraries(server PRIVATE server_lib project_warnings)
    target_compile_definitions(server PRIVATE PROJECT_ROOT_DIRECTORY="${PROJECT_ROOT_DIRECTORY}")
endif()


if (BUILD_CLIENT) 
    add_subdirectory(client)
endif()