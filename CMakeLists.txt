cmake_minimum_required(VERSION 3.28)
project(TheGame LANGUAGES CXX RC)

if(NOT CMAKE_GENERATOR MATCHES "Visual Studio")
	message(FATAL_ERROR "The Game uses C++20 header units, which only the Visual Studio generators support.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_compile_definitions(UNICODE _UNICODE)

enable_testing()

add_subdirectory(AssistantAI)
add_subdirectory(Server)
add_subdirectory(Client)
add_subdirectory(Tests)
