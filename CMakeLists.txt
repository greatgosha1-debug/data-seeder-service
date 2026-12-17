cmake_minimum_required(VERSION 3.20)

project(data-seeder-service VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PostgreSQL REQUIRED)

add_library(seeder_core
    src/csv_reader.cpp
)
target_include_directories(seeder_core PUBLIC include)

add_executable(data_seeder_service
    src/main.cpp
)
target_link_libraries(data_seeder_service PRIVATE seeder_core PostgreSQL::PostgreSQL)

if(MSVC)
    target_compile_options(seeder_core PRIVATE /W4 /permissive-)
    target_compile_options(data_seeder_service PRIVATE /W4 /permissive-)
else()
    target_compile_options(seeder_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(data_seeder_service PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()

add_executable(csv_reader_tests
    tests/csv_reader_tests.cpp
)
target_link_libraries(csv_reader_tests PRIVATE seeder_core)

if(MSVC)
    target_compile_options(csv_reader_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(csv_reader_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(
    NAME csv_reader_tests
    COMMAND csv_reader_tests ${CMAKE_CURRENT_SOURCE_DIR}/data/users.csv
)

