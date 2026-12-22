# Author: Jorge Echavarria Build the independent pulse submission helper against
# a reviewed MQSS Client.
cmake_minimum_required(VERSION 3.25)
project(MQSSPulseAdapter LANGUAGES CXX C)
set(CMAKE_CXX_STANDARD 17)
set(MQSS_CLIENT_SOURCE_DIR
    ""
    CACHE PATH "Pinned MQSS Client checkout")
if(NOT EXISTS "${MQSS_CLIENT_SOURCE_DIR}/CMakeLists.txt")
  message(FATAL_ERROR "Specify MQSS_CLIENT_SOURCE_DIR")
endif()
add_subdirectory("${MQSS_CLIENT_SOURCE_DIR}" mqss-client)
add_executable(mqss-pulse-submit submit.cpp)
target_link_libraries(mqss-pulse-submit PRIVATE mqss_client)
