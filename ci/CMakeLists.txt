# Builds the library the way a project that uses it does (add_subdirectory),
# plus a program that includes every public header and links to the library,
# so a header that stops compiling under a newer standard is caught too.
#
#   python3 thirdparty/build_dependencies.py
#   cmake -S ci -B build -G Ninja -DCMAKE_CXX_STANDARD=23
#   cmake --build build && ./build/bin/include_all
cmake_minimum_required(VERSION 3.27)
project(OpenGLCI LANGUAGES C CXX)

set(OPENGL_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")

if(NOT EXISTS "${OPENGL_ROOT}/thirdparty/include/GL/glew.h")
    message(FATAL_ERROR "Run thirdparty/build_dependencies.py first.")
endif()

# The library copies GLEW next to the binaries.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
add_subdirectory("${OPENGL_ROOT}" OpenGL)

file(GLOB_RECURSE public_headers
    RELATIVE "${OPENGL_ROOT}/include"
    "${OPENGL_ROOT}/include/open_gl/*.hpp")
list(SORT public_headers)

set(include_all_source "")
foreach(header IN LISTS public_headers)
    string(APPEND include_all_source "#include \"${header}\"\n")
endforeach()
string(APPEND include_all_source "\nint main()\n{\n    return 0;\n}\n")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/include_all.cpp" CONTENT "${include_all_source}")

add_executable(include_all "${CMAKE_BINARY_DIR}/include_all.cpp")
target_include_directories(include_all PRIVATE
    "${OPENGL_ROOT}/include"
    "${OPENGL_ROOT}/thirdparty/include")
target_link_libraries(include_all PRIVATE OpenGL)
