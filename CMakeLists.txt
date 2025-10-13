set(OPENGL_PROJECT "OpenGL")

find_package(OpenGL REQUIRED)

if(OPENGL_REBUILD_THIRDPARTY)
    execute_process(COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/build_dependencies.py")
endif()

file(
    GLOB_RECURSE OPENGL_BINS_LIST
    "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/bins/*.*"
)

file(
    GLOB_RECURSE OPENGL_LIBS_LIST
    "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/libs/*.*"
)

foreach (BIN_FILE ${OPENGL_BINS_LIST})
    file(COPY ${BIN_FILE} DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
endforeach ()

foreach (LIB_FILE ${OPENGL_LIBS_LIST})
    file(COPY ${LIB_FILE} DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
endforeach ()

file(
    GLOB_RECURSE ENGINE_OPENGL_CODE_LIST
    LIST_DIRECTORIES false
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c*"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/open_gl/*.h*"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/open_gl/*.inl"
)

add_library(${OPENGL_PROJECT} SHARED ${ENGINE_OPENGL_CODE_LIST})

target_compile_features(${OPENGL_PROJECT} PRIVATE cxx_std_17)
target_include_directories(${OPENGL_PROJECT} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/include
)
target_link_libraries(${OPENGL_PROJECT} ${OPENGL_BINS_LIST} OpenGL::GL)

foreach(CODE_FILE IN ITEMS ${ENGINE_OPENGL_CODE_LIST})
    get_filename_component(CODE_FILE_PATH "${CODE_FILE}" PATH)
    file(RELATIVE_PATH CODE_FILE_RELATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/" "${CODE_FILE_PATH}")
    string(REPLACE "\\" "/" GROUP_PATH "${CODE_FILE_RELATIVE_PATH}")
    file(RELATIVE_PATH EXTERNAL_INCLUDE_RELATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/" "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/include")
    string(REPLACE ${EXTERNAL_INCLUDE_RELATIVE_PATH} "" GROUP_PATH "${GROUP_PATH}")
    string(REPLACE "src" "" GROUP_PATH "${GROUP_PATH}")
    string(REPLACE "include/open_gl" "" GROUP_PATH "${GROUP_PATH}")
    source_group("${GROUP_PATH}" FILES "${CODE_FILE}")
endforeach()
