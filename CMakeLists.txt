cmake_minimum_required(VERSION 3.15)
project(semanticfilesearch)

# Use C++17 for filesystem support
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Try to find ONNX Runtime, but proceed if it's not available
find_path(ONNXRUNTIME_INCLUDE_DIR onnxruntime_cxx_api.h)
find_library(ONNXRUNTIME_LIB onnxruntime)

include_directories(${CMAKE_SOURCE_DIR}/src/include)
if(ONNXRUNTIME_INCLUDE_DIR)
    include_directories(${ONNXRUNTIME_INCLUDE_DIR})
endif()

set(PROJECT_SOURCES
    src/crawler.cpp
    src/database.cpp
    src/indexer.cpp
    src/tokenizer.cpp
    src/embeddings.cpp
    src/hash.cpp
    src/trie.cpp
    src/sqlite3.c)

add_library(semanticfilesearch_lib STATIC ${PROJECT_SOURCES})
target_include_directories(semanticfilesearch_lib PUBLIC ${CMAKE_SOURCE_DIR}/src/include)

if(ONNXRUNTIME_INCLUDE_DIR AND ONNXRUNTIME_LIB)
    target_compile_definitions(semanticfilesearch_lib PRIVATE USE_ONNXRUNTIME)
    target_link_libraries(semanticfilesearch_lib PRIVATE ${ONNXRUNTIME_LIB})
else()
    message(STATUS "ONNX Runtime not found; embeddings will be disabled.")
endif()

add_executable(semanticfilesearch src/main.cpp)
target_link_libraries(semanticfilesearch PRIVATE semanticfilesearch_lib)

enable_testing()
add_executable(semanticfilesearch_test tests/test_semanticfilesearch.cpp)
target_link_libraries(semanticfilesearch_test PRIVATE semanticfilesearch_lib)
add_test(NAME semanticfilesearch_test COMMAND semanticfilesearch_test)

# On some MinGW toolchains the codecvt/filesystem symbols need explicit linking
if(MINGW)
	target_link_libraries(semanticfilesearch stdc++)
	# Some GCC/MinGW setups require linking the filesystem compatibility library
	target_link_libraries(semanticfilesearch stdc++fs)
endif()
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
	# Older libstdc++ required separate filesystem library
	target_link_libraries(semanticfilesearch stdc++fs)
endif()