cmake_minimum_required(VERSION 3.16)

project(cpp_http_server LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

include_directories(include)

add_executable(server
    src/server/server.cpp
    src/router/Router.cpp
    src/service/UserService.cpp
    src/dao/UserDao.cpp
    src/dao/MysqlConnectionPool.cpp
    src/common/Logger.cpp
)

target_link_libraries(server
    PRIVATE
    Threads::Threads
    mysqlclient
    crypt
)

target_compile_options(server PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

