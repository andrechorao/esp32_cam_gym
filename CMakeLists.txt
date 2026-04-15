cmake_minimum_required(VERSION 3.16)

# Set the extra component directories so IDF picks up our local components
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/components")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(esp32_cam_stream)
