cmake_minimum_required(VERSION 3.20)
project(Warcraft2AndroidPort LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
if(ANDROID)
 # SDLActivity loads libSDL3.so before the game's libmain.so.
 set(SDL_SHARED ON CACHE BOOL "" FORCE)
 set(SDL_STATIC OFF CACHE BOOL "" FORCE)
else()
 set(SDL_SHARED OFF CACHE BOOL "" FORCE)
 set(SDL_STATIC ON CACHE BOOL "" FORCE)
endif()
set(SDL_TEST OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3 GIT_REPOSITORY https://github.com/libsdl-org/SDL.git GIT_TAG release-3.2.10 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(SDL3)
set(WC2_ENGINE_SOURCES
 src/main.cpp
 src/engine/Game.cpp
 src/engine/Map.cpp
 src/engine/UnitSystem.cpp
 src/engine/Economy.cpp
 src/engine/ResourceSystem.cpp
 src/engine/BuildingSystem.cpp
 src/engine/StrategicAI.cpp
 src/engine/SpriteAssets.cpp
 src/engine/AudioSystem.cpp
)
if(ANDROID)
 add_library(main SHARED ${WC2_ENGINE_SOURCES})
 set(WC2_TARGET main)
 # SDLActivity calls the exported SDL_main symbol by name through JNI.
 # Define these explicitly so the game target always exports that exact entry point.
 target_compile_definitions(${WC2_TARGET} PRIVATE SDL_MAIN_NEEDED SDL_MAIN_EXPORTED)
else()
 add_executable(warcraft2_port ${WC2_ENGINE_SOURCES})
 set(WC2_TARGET warcraft2_port)
endif()
target_include_directories(${WC2_TARGET} PRIVATE src)
if(ANDROID)
 # Native startup diagnostics use Android's system log API directly.
 target_link_libraries(${WC2_TARGET} PRIVATE SDL3::SDL3 log)
else()
 target_link_libraries(${WC2_TARGET} PRIVATE SDL3::SDL3)
endif()
include(CTest)
if(BUILD_TESTING AND NOT ANDROID)
 add_executable(map_test tests/map_test.cpp src/engine/Map.cpp)
 target_include_directories(map_test PRIVATE src)
 target_compile_options(map_test PRIVATE -UNDEBUG)
 add_test(NAME map_test COMMAND map_test)
 add_executable(unit_test tests/unit_test.cpp src/engine/Map.cpp src/engine/UnitSystem.cpp src/engine/Economy.cpp src/engine/ResourceSystem.cpp)
 target_include_directories(unit_test PRIVATE src)
 target_compile_options(unit_test PRIVATE -UNDEBUG)
 add_test(NAME unit_test COMMAND unit_test)
 add_executable(economy_test tests/economy_test.cpp src/engine/Map.cpp src/engine/Economy.cpp src/engine/ResourceSystem.cpp src/engine/BuildingSystem.cpp src/engine/UnitSystem.cpp)
 target_include_directories(economy_test PRIVATE src)
 target_compile_options(economy_test PRIVATE -UNDEBUG)
 add_test(NAME economy_test COMMAND economy_test)
 add_executable(strategic_ai_test tests/strategic_ai_test.cpp src/engine/Map.cpp src/engine/UnitSystem.cpp src/engine/Economy.cpp src/engine/ResourceSystem.cpp src/engine/BuildingSystem.cpp src/engine/StrategicAI.cpp)
 target_include_directories(strategic_ai_test PRIVATE src)
 target_compile_options(strategic_ai_test PRIVATE -UNDEBUG)
 add_test(NAME strategic_ai_test COMMAND strategic_ai_test)
endif()
