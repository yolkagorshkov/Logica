cmake_minimum_required(VERSION 3.28)
project(Logica LANGUAGES C CXX) # Добавили C, так как исходник GLAD написан на C

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(FETCHCONTENT_QUIET OFF)
include(FetchContent)

# 1. Подключаем SFML
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM
)
FetchContent_MakeAvailable(SFML)

# 2. Подключаем GLAD

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG v0.1.36
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
)

set(GLAD_PROFILE "compatibility" CACHE STRING "" FORCE)
set(GLAD_API "gl=3.3" CACHE STRING "" FORCE)
set(GLAD_GENERATOR "c" CACHE STRING "" FORCE)

FetchContent_MakeAvailable(glad)

# 3. Сборка
add_executable(Logica
    src/main.cpp
    src/App/Application.cpp
    src/Blocks/BasicBlocks.cpp
    src/Blocks/LogicBlocks.cpp
    src/Blocks/BlockRegistry.cpp
    #src/Core/Architecture/VoxelGrid.cpp
    #src/Core/Architecture/LightManager.cpp
    #src/Core/Architecture/Raycast.cpp
    #src/Render/Camera.cpp
    #src/Render/ShaderLoader.cpp
    src/Render/RaymarchRenderer.cpp
    #src/Render/HUDRenderer.cpp
)

target_include_directories(Logica PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_features(Logica PRIVATE cxx_std_17)

# Линковка
target_link_libraries(Logica PRIVATE SFML::Graphics glad)
