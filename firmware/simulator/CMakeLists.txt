cmake_minimum_required(VERSION 3.22)

set(EXTRA_COMPONENT_DIRS "../components")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# Build only what main really needs.
idf_build_set_property(MINIMAL_BUILD ON)
project(golf_simulator)
