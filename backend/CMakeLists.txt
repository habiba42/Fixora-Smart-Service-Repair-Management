
cmake_minimum_required(VERSION 3.15)

project(FixoraBackend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Drogon CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)

add_executable(fixora_backend main.cpp)
target_include_directories(fixora_backend PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(fixora_backend PRIVATE
    Drogon::Drogon
    OpenSSL::Crypto
)
