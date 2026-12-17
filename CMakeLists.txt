cmake_minimum_required(VERSION 4.0)
project(snaky_strings VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_SHARED_LIBS "Build using a shared library." ON)

include(FetchContent)
FetchContent_Declare(exprium GIT_REPOSITORY https://github.com/lojelly/Exprium.git GIT_TAG main)
FetchContent_MakeAvailable(exprium)

add_library(snaky_strings "${CMAKE_CURRENT_SOURCE_DIR}/src/snaky_strings.c")

if(BUILD_SHARED_LIBS)
	target_compile_definitions(snaky_strings PRIVATE SNAKY_EXPORTS PUBLIC SNAKY_DLL)
endif()

target_include_directories(snaky_strings PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_link_libraries(snaky_strings PUBLIC exprium)

# testing lib | you can safely remove it:
add_subdirectory(test)
