cmake_minimum_required(VERSION 3.30)
project(ImageResize VERSION 0.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)

set(VCPKG_TARGET_TRIPLET x64-windows)

include("C:/Resize/vcpkg/scripts/buildsystems/vcpkg.cmake")

file(GLOB SOURCES
        include/*.h
        src/*.cpp
)

# Find packages
find_package(OpenCL REQUIRED)
find_package(PNG REQUIRED)

add_executable(${PROJECT_NAME} ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE ${OpenCL_INCLUDE_DIRS}
        PRIVATE ${PNG_INCLUDE_DIRS})
# Link Libraries
target_link_libraries(${PROJECT_NAME} PRIVATE ${OpenCL_LIBRARIES}
        PRIVATE ${PNG_LIBRARIES})
#target_link_libraries(${PROJECT_NAME} PRIVATE OpenCL::OpenCL PNG::PNG)

target_include_directories(${PROJECT_NAME} PRIVATE include)




