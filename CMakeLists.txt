cmake_minimum_required(VERSION 3.15)
project(AssetInspectorCore)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Globális kimeneti könyvtárak beállítása. 
# Így minden DLL, EXE és LIB automatikusan a build/bin/<CONFIG> mappába kerül, tisztán, ütközésmentesen.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/Core)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/Core/common)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/Core/asset)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/Core/metadata)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/Core/pipeline)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src/Core/render)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/external/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/external/sqlite3)

# 1. SQLite könyvtár
add_library(sqlite3_lib STATIC
    external/sqlite3/sqlite3.c
)
target_include_directories(sqlite3_lib PUBLIC external/sqlite3)

# 2. Natív AssetCore DLL
add_library(AssetCore SHARED
    src/Core/common/Utils.cpp
    src/Core/common/SHA256.cpp
    src/Core/asset/AssetDatabase.cpp
    src/Core/asset/ModelLoader.cpp
    src/Core/metadata/MetadataManager.cpp
    src/Core/pipeline/HashCalculator.cpp
    src/Core/pipeline/DependencyTracker.cpp
    src/Core/pipeline/BinaryExporter.cpp
    src/Core/pipeline/IncrementalBuilder.cpp
)

set_target_properties(AssetCore PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS TRUE)

target_link_libraries(AssetCore PRIVATE sqlite3_lib)

# 3. Managed AssetBridge (CLR) DLL
add_library(AssetBridge SHARED
    src/Interop/AssetBridge.cpp
)

# CLR engedélyezése az AssetBridge-hez
set_target_properties(AssetBridge PROPERTIES
    COMMON_LANGUAGE_RUNTIME    ""
    VS_DOTNET_REFERENCES       "System;System.Core;System.Data"
)

# Összekötés: A CMake most már garantáltan megtalálja az AssetCore-t
target_link_libraries(AssetBridge PRIVATE AssetCore)

target_link_options(AssetBridge PRIVATE "/FORCE:MULTIPLE")