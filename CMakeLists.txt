cmake_minimum_required(VERSION 3.10)
project(adaptive_ai_gateway)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenSSL REQUIRED)
find_package(CURL REQUIRED)

file(GLOB_RECURSE HTTP_SERVER_SRC
    "${PROJECT_SOURCE_DIR}/HttpServer/src/*.cpp"
)

# LearningServer V0.1 is stateless and does not use the database module.
list(FILTER HTTP_SERVER_SRC EXCLUDE REGEX "/utils/db/")

file(GLOB_RECURSE LEARNING_SERVER_SRC
    "${PROJECT_SOURCE_DIR}/WebApps/LearningServer/src/*.cpp"
)

add_executable(learning_server
    ${HTTP_SERVER_SRC}
    ${LEARNING_SERVER_SRC}
)

target_include_directories(learning_server PRIVATE
    ${PROJECT_SOURCE_DIR}/HttpServer/include
    ${PROJECT_SOURCE_DIR}/WebApps/LearningServer/include
    ${OPENSSL_INCLUDE_DIR}
)

target_link_libraries(learning_server
    pthread
    muduo_net
    muduo_base
    ssl
    crypto
    CURL::libcurl
)

message(STATUS "HTTP Server sources: ${HTTP_SERVER_SRC}")
message(STATUS "Learning Server sources: ${LEARNING_SERVER_SRC}")