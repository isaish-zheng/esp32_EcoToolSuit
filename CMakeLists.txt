# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.5)

get_filename_component(PROJECT_NAME ${CMAKE_CURRENT_SOURCE_DIR} NAME)
string(REGEX REPLACE "^[^_]*_" "" PROJECT_NAME ${PROJECT_NAME})
string(REGEX REPLACE "_[^_]*$" "" PROJECT_NAME ${PROJECT_NAME})
# string(REGEX REPLACE "^.*_" "" PROJECT_NAME ${PROJECT_NAME})
add_compile_definitions(-DPROJECT_NAME="${PROJECT_NAME}")
message(WARNING "Project name: ${PROJECT_NAME}")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# set(EXCLUDE_COMPONENTS "canopennode")
project(${PROJECT_NAME})

# Add the OD.h and OD.c files path for canopennode component
idf_build_get_property(build_components BUILD_COMPONENTS)
list(FIND build_components "canopennode" comp_index)
if (comp_index GREATER -1)
    idf_component_get_property(canopennode_lib canopennode COMPONENT_LIB)
    target_include_directories(${canopennode_lib} PRIVATE ${CMAKE_SOURCE_DIR}/main/sdoc/co)
endif ()