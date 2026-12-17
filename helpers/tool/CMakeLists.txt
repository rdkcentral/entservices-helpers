# If not stated otherwise in this file or this component's LICENSE file the
# following copyright and licenses apply:
#
# Copyright 2026 RDK Management
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# Version string printed by "HelperTool --version": <latest git tag>-<BUILD_REFERENCE>
# (same scheme as DobbyTool). BUILD_REFERENCE is the commit sha passed by the recipe.
set(BUILD_REFERENCE "" CACHE STRING "Commit hash used to build entservices-helpers")
set(HELPERS_TAG "" CACHE STRING "Version tag of entservices-helpers (defaults to latest git tag)")

if(NOT HELPERS_TAG)
    find_package(Git QUIET)
    if(GIT_FOUND)
        execute_process(
            COMMAND ${GIT_EXECUTABLE} describe --tags --abbrev=0
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            OUTPUT_VARIABLE HELPERS_TAG
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET)
    endif()
endif()
if(NOT HELPERS_TAG)
    set(HELPERS_TAG "unknown")
endif()

add_executable(HelperTool HelperTool.cpp)

# Only the standard library and libdl are needed, the tool does not link against Thunder.
target_include_directories(HelperTool PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_compile_definitions(HelperTool PRIVATE
    HELPERS_VERSION="${HELPERS_TAG}-${BUILD_REFERENCE}")
target_link_libraries(HelperTool PRIVATE ${CMAKE_DL_LIBS})
set_target_properties(HelperTool PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED ON)

install(TARGETS HelperTool RUNTIME DESTINATION bin)
