cmake_minimum_required(VERSION 3.20)
project(escan LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(escan
    src/main.cpp
    src/cli.cpp
    src/Dynamic.cpp
    src/ElfParse.cpp
    src/NameTables.cpp
    src/Notes.cpp
    src/ParseSegments.cpp
    src/Reader.cpp
    src/Relocations.cpp
    src/SectionMap.cpp
    src/Versions.cpp
)

target_include_directories(escan PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(escan PRIVATE /W4)
else()
    target_compile_options(escan PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    target_compile_definitions(escan PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(escan PRIVATE dbghelp)
endif()
