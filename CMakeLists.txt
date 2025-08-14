cmake_minimum_required(VERSION 3.16)
project(qos VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Try Qt6 first, then fall back to Qt5
find_package(Qt6 QUIET COMPONENTS Core)
if(NOT Qt6_FOUND)
    find_package(Qt5 REQUIRED COMPONENTS Core)
endif()

set(CMAKE_AUTOMOC ON)

# Include directories
include_directories(src)

# Source files
set(SOURCES
    main.cpp
    src/message.cpp
    src/master.cpp
    src/node.cpp
    src/publisher.cpp
    src/subscriber.cpp
)

# Header files
set(HEADERS
    src/message.h
    src/master.h
    src/node.h
    src/node_impl.hpp
    src/publisher.h
    src/subscriber.h
)

add_executable(qos ${SOURCES} ${HEADERS})

# Link against the appropriate Qt version
if(Qt6_FOUND)
    target_link_libraries(qos Qt6::Core)
else()
    target_link_libraries(qos Qt5::Core)
endif()
