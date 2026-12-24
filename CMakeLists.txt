cmake_minimum_required(VERSION 3.16)
project(ModifiedBTreeAssignment2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(btree_core
    src/node_io.cpp
    src/index_file.cpp
    src/search_insert.cpp
    src/insert_overflow.cpp
    src/delete_record.cpp
)

target_include_directories(btree_core PUBLIC include)
if (MSVC)
    target_compile_options(btree_core PRIVATE /W4)
else()
    target_compile_options(btree_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(btree_app src/main.cpp)
target_link_libraries(btree_app PRIVATE btree_core)

add_executable(btree_tests tests/test_runner.cpp)
target_link_libraries(btree_tests PRIVATE btree_core)

enable_testing()
add_test(NAME ModifiedBTreeTests COMMAND btree_tests)
