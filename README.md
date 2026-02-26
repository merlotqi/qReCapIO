# qReCapIO

An IO library that supports CloudCompare point cloud format and Autodesk ReCap software point cloud data format.

## Overview

This library provides functionality to read and write point cloud data in both CloudCompare and Autodesk ReCap formats. It serves as an interface between these two popular point cloud processing ecosystems.

## About Autodesk ReCap

**Important:** Autodesk ReCap is commercial software, and the ReCap SDK is required to work with ReCap data formats.

To use this library with ReCap functionality, you must download the ReCap SDK from the official Autodesk website:

[Autodesk ReCap SDK Download](https://www.autodesk.com/products/recap/overview)

## Build Configuration

The `cmake/FindReCap.cmake` file is provided to simplify the linking process after you have downloaded and installed the ReCap SDK. This CMake module helps locate the ReCap libraries and headers in your system.

### Usage with CMake

```cmake
find_package(ReCap REQUIRED)
target_link_libraries(your_target ReCap::ReCap)
```

## Limitations

**This is example code and cannot be directly compiled as a submodule in CloudCompare.**

The code provided here serves as a reference implementation and starting point for integrating ReCap format support into your own projects. To use this with CloudCompare, you would need to adapt the code structure and build system to match CloudCompare's requirements.

## Features

- Read/write support for CloudCompare point cloud formats
- Read/write support for Autodesk ReCap point cloud formats (requires ReCap SDK)
- CMake-based build system
- Cross-platform compatibility

## Dependencies

- CMake (version 3.10 or later)
- Autodesk ReCap SDK (for ReCap format support)
- CloudCompare development headers (for CloudCompare format support)
