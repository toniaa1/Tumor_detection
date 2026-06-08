cmake_minimum_required(VERSION 3.10)

# Name your project
project(OpenCVProject)

# Find the OpenCV library
find_package(OpenCV REQUIRED)

# Include OpenCV headers
include_directories(${OpenCV_INCLUDE_DIRS})

# Create the executable from your C++ file
add_executable(project project.cpp)

# Link the OpenCV libraries to your executable
target_link_libraries(project ${OpenCV_LIBS})