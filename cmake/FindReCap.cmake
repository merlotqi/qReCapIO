# FindReCap.cmake
# Located at: ${ReCap_ROOT}/Lib/cmake/FindReCap.cmake
# Usage: find_package(ReCap REQUIRED)

cmake_minimum_required(VERSION 3.10)

# Get the path of this script
get_filename_component(_CMAKE_CURRENT_LIST_DIR "${CMAKE_CURRENT_LIST_FILE}" PATH)

# Calculate root directory (Lib/cmake -> .. -> .. -> ReCap root)
get_filename_component(ReCap_ROOT_DIR "${_CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)

# Verify the root directory
if(NOT EXISTS "${ReCap_ROOT_DIR}" OR NOT EXISTS "${ReCap_ROOT_DIR}/Include" OR NOT EXISTS "${ReCap_ROOT_DIR}/Lib")
    message(WARNING "Invalid ReCap directory structure at: ${ReCap_ROOT_DIR}")
    set(ReCap_FOUND FALSE)
    return()
endif()

message(STATUS "Found ReCap SDK at: ${ReCap_ROOT_DIR}")

# Set basic directories
set(ReCap_INCLUDE_DIR "${ReCap_ROOT_DIR}/Include")
set(ReCap_LIBRARY_DIR "${ReCap_ROOT_DIR}/Lib")

# Find all library files
file(GLOB ReCap_LIBRARY_FILES 
    "${ReCap_LIBRARY_DIR}/*.lib"
)

if(NOT ReCap_LIBRARY_FILES)
    message(WARNING "No .lib files found in ${ReCap_LIBRARY_DIR}")
    set(ReCap_FOUND FALSE)
    return()
endif()

message(STATUS "Found ReCap libraries:")
foreach(lib ${ReCap_LIBRARY_FILES})
    get_filename_component(lib_name ${lib} NAME)
    message(STATUS "  ${lib_name}")
endforeach()

# Build include directories list
set(ReCap_INCLUDE_DIRS
    ${ReCap_INCLUDE_DIR}                    # Include root
    ${ReCap_INCLUDE_DIR}/gelib             # Required by specification
)

# Add optional include subdirectories if they exist
set(_OPTIONAL_INCLUDE_SUBDIRS
    data
    foundation
    importexport
    managedAPI
)

foreach(subdir ${_OPTIONAL_INCLUDE_SUBDIRS})
    set(_full_path "${ReCap_INCLUDE_DIR}/${subdir}")
    if(EXISTS "${_full_path}")
        list(APPEND ReCap_INCLUDE_DIRS ${_full_path})
    endif()
endforeach()

# Remove duplicates
list(REMOVE_DUPLICATES ReCap_INCLUDE_DIRS)

# Set compile definitions
set(ReCap_DEFINITIONS GE_NO_ACAD)

# For backward compatibility
set(ReCap_INCLUDE_DIR ${ReCap_INCLUDE_DIR})
set(ReCap_GELIB_INCLUDE_DIR "${ReCap_INCLUDE_DIR}/gelib")

# Check if gelib directory exists
if(NOT EXISTS "${ReCap_GELIB_INCLUDE_DIR}")
    message(WARNING "gelib directory not found at: ${ReCap_GELIB_INCLUDE_DIR}")
endif()

# Create imported target
if(NOT TARGET ReCap::ReCap)
    add_library(ReCap::ReCap INTERFACE IMPORTED)
    
    # Set include directories
    target_include_directories(ReCap::ReCap INTERFACE ${ReCap_INCLUDE_DIRS})
    
    # Set compile definitions
    target_compile_definitions(ReCap::ReCap INTERFACE ${ReCap_DEFINITIONS})
    
    # Link all libraries
    target_link_libraries(ReCap::ReCap INTERFACE ${ReCap_LIBRARY_FILES})
    
    # Set link directories (CMake 3.13+)
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.13)
        target_link_directories(ReCap::ReCap INTERFACE ${ReCap_LIBRARY_DIR})
    endif()
    
    # For CMake < 3.13, we need to use link_directories
    if(CMAKE_VERSION VERSION_LESS 3.13)
        link_directories(${ReCap_LIBRARY_DIR})
    endif()
endif()

# Also create a simple target for backward compatibility
if(NOT TARGET ReCap)
    add_library(ReCap INTERFACE IMPORTED)
    target_link_libraries(ReCap INTERFACE ReCap::ReCap)
endif()

# Set ReCap_FOUND
set(ReCap_FOUND TRUE)

# Provide variables for find_package_handle_standard_args compatibility
set(ReCap_VERSION "26.0.2")  # Adjust based on your SDK version

# Handle find_package arguments
include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(ReCap
    REQUIRED_VARS 
        ReCap_ROOT_DIR
        ReCap_INCLUDE_DIR
        ReCap_LIBRARY_FILES
    VERSION_VAR ReCap_VERSION
)

# Print configuration summary
message(STATUS "ReCap Configuration Summary:")
message(STATUS "  Root Directory: ${ReCap_ROOT_DIR}")
message(STATUS "  Include Directories:")
foreach(inc_dir ${ReCap_INCLUDE_DIRS})
    if(EXISTS "${inc_dir}")
        message(STATUS "    [✓] ${inc_dir}")
    else()
        message(STATUS "    [✗] ${inc_dir}")
    endif()
endforeach()
message(STATUS "  Libraries: ${ReCap_LIBRARY_FILES}")
message(STATUS "  Definitions: ${ReCap_DEFINITIONS}")

# Mark variables as advanced
mark_as_advanced(
    ReCap_ROOT_DIR
    ReCap_INCLUDE_DIR
    ReCap_GELIB_INCLUDE_DIR
    ReCap_LIBRARY_DIR
)