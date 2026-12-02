cmake_minimum_required(VERSION 3.16)
project(bernoulli C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Visual Studio: put the C++ runtime inside the .exe (must be set before raylib)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Windows only: -DHIDE_CONSOLE=ON hides the black console window
option(HIDE_CONSOLE "Windows: hide the console window" OFF)

# raylib: use an installed one if there is one, otherwise download it
# (a plain download, so git is not needed on Windows)
find_package(raylib QUIET)
if(NOT raylib_FOUND)
  include(FetchContent)
  if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
  endif()
  set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz)
  FetchContent_MakeAvailable(raylib)
endif()

# every .cpp in src/ is added automatically
file(GLOB SOURCES CONFIGURE_DEPENDS src/*.cpp)

add_executable(bernoulli ${SOURCES})
target_include_directories(bernoulli PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(bernoulli PRIVATE raylib)

# warnings
if(MSVC)
  target_compile_options(bernoulli PRIVATE /W4)
else()
  target_compile_options(bernoulli PRIVATE -Wall -Wextra)
endif()

if(WIN32)
  # MinGW: no extra .dll files needed next to the .exe
  if(NOT MSVC)
    target_link_options(bernoulli PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  if(HIDE_CONSOLE)
    if(MSVC)
      target_link_options(bernoulli PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
    else()
      target_link_options(bernoulli PRIVATE -mwindows)
    endif()
  endif()
endif()

# copy config.txt next to the program after every build
if(EXISTS ${CMAKE_SOURCE_DIR}/config.txt)
  add_custom_command(TARGET bernoulli POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/config.txt $<TARGET_FILE_DIR:bernoulli>/config.txt)
endif()
