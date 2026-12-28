# CMake Template https://github.com/raysan5/raylib/blob/99cb82a82ce9973d45e61ad24ad9899e6f1d0d38/projects/CMake/CMakeLists.txt
cmake_minimum_required(VERSION 3.11) # FetchContent is available in 3.11+
project(fourier_series C)

if (NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Generate compile_commands.json
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Dependencies
set(RAYLIB_VERSION 5.5)
find_package(raylib ${RAYLIB_VERSION} QUIET) # QUIET or REQUIRED
if (NOT raylib_FOUND) # If there's none, fetch and build raylib
  include(FetchContent)
  FetchContent_Declare(
    raylib
    DOWNLOAD_EXTRACT_TIMESTAMP OFF
    URL https://github.com/raysan5/raylib/archive/refs/tags/${RAYLIB_VERSION}.tar.gz
  )
  FetchContent_GetProperties(raylib)
  if (NOT raylib_POPULATED) # Have we downloaded raylib yet?
    set(FETCHCONTENT_QUIET NO)
    FetchContent_MakeAvailable(raylib)
  endif()
endif()

# Our Project

add_executable(
  ${PROJECT_NAME}
  main.c
  src/bloom.c
  src/cycloid.c
  src/fourier.c
  src/lines.c
  src/readPoints.c
  src/sketch.c
  src/trails.c
  src/ink.c
  src/view.c
)
#set(raylib_VERBOSE 1)
target_link_libraries(${PROJECT_NAME} raylib)
if (UNIX)
    target_link_libraries(${PROJECT_NAME} m)
endif()

# Web Configurations, use web/build.sh
if ("${PLATFORM}" STREQUAL "Web")
    set_target_properties(${PROJECT_NAME} PROPERTIES SUFFIX ".html") # Tell Emscripten to build an example.html file.
    set_target_properties(${PROJECT_NAME} PROPERTIES LINK_DEPENDS ${CMAKE_SOURCE_DIR}/web/minshell.html)
    target_compile_definitions(${PROJECT_NAME} PRIVATE PLATFORM_WEB)
    target_link_options(${PROJECT_NAME} PRIVATE
      -sUSE_GLFW=3
      -sALLOW_MEMORY_GROWTH=1
      -sGL_ENABLE_GET_PROC_ADDRESS=1
      # only the points, the images they were made from are not needed
      --preload-file ${CMAKE_SOURCE_DIR}/assets/points-svg@assets/points-svg
      --exclude-file */file.txt
      --shell-file ${CMAKE_SOURCE_DIR}/web/minshell.html
    )
endif()

# Checks if OSX and links appropriate frameworks (Only required on MacOS)
if (APPLE)
    target_link_libraries(${PROJECT_NAME} "-framework IOKit")
    target_link_libraries(${PROJECT_NAME} "-framework Cocoa")
    target_link_libraries(${PROJECT_NAME} "-framework OpenGL")
endif()
