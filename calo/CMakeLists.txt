cmake_minimum_required(VERSION 3.16)
project(calo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Geant4 REQUIRED)
include(${Geant4_USE_FILE})

file(GLOB SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc)

add_executable(calo ${SOURCES})
target_include_directories(calo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(calo ${Geant4_LIBRARIES})
