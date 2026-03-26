cmake_minimum_required(VERSION 3.10)
project(PLCM_ImageEncryption)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find OpenCV
find_package(OpenCV REQUIRED)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)
include_directories(${OpenCV_INCLUDE_DIRS})

# Source files
set(SOURCES
    src/main.cpp
    src/encryption.cpp
)

set(HEADERS
    src/plcm.h
    src/encryption.h
)

# Create unified executable (supports both encrypt and decrypt modes)
add_executable(plcm_tool ${SOURCES} ${HEADERS})
target_link_libraries(plcm_tool PUBLIC ${OpenCV_LIBS})

# Create symlinks for convenience
add_custom_target(symlinks ALL
    COMMAND ${CMAKE_COMMAND} -E create_symlink plcm_tool plcm_encrypt
    COMMAND ${CMAKE_COMMAND} -E create_symlink plcm_tool plcm_decrypt
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

# Installation
install(TARGETS plcm_tool DESTINATION bin)

# Print build info
message(STATUS "OpenCV version: ${OpenCV_VERSION}")
message(STATUS "Building PLCM encryption/decryption tool")
message(STATUS "Executables: plcm_tool (plcm_encrypt, plcm_decrypt)")
