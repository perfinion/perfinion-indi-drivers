cmake_minimum_required(VERSION 3.10)

project(indi_virtual_dustcap)

set(CMAKE_CXX_STANDARD 17)

find_package(PkgConfig REQUIRED)
pkg_check_modules(INDI REQUIRED libindi)

include_directories(${INDI_INCLUDE_DIRS})
link_directories(${INDI_LIBRARY_DIRS})

set(virtual_dustcap_SRCS
    virtual_dustcap.cpp
)

add_executable(indi_virtual_dustcap ${virtual_dustcap_SRCS})

target_link_libraries(indi_virtual_dustcap ${INDI_LIBRARIES} indidriver)

install(TARGETS indi_virtual_dustcap DESTINATION bin)
