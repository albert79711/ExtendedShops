# ExtendedShops with CMake: the same sources, flags and libraries as ./build.sh (which stays the build the CI and the
# release use). CMake is here for editors and tools: it writes build/cmake/compile_commands.json.
#   cmake -B build/cmake -DCMAKE_TOOLCHAIN_FILE=tools/cmake/mingw-w64.cmake -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/cmake -j            -> build/cmake/ExtendedShops.asi
#   ctest --test-dir build/cmake            -> the tests (Windows, or Linux with Wine)
cmake_minimum_required(VERSION 3.20)
project(ExtendedShops LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON) # build.sh compiles with -std=c++20 on MinGW, which keeps the GNU extensions on
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_FLAGS_RELEASE "-O2") # as build.sh
set(CMAKE_C_FLAGS_RELEASE "-O2")

add_library(minhook STATIC
    third_party/minhook/src/hook.c
    third_party/minhook/src/buffer.c
    third_party/minhook/src/trampoline.c
    third_party/minhook/src/hde/hde64.c)
target_include_directories(minhook PUBLIC third_party/minhook/include)
target_compile_options(minhook PRIVATE -w)

# Every src/<module>/*.cpp is part of the mod, as in build.sh.
file(GLOB ES_SOURCES CONFIGURE_DEPENDS src/*/*.cpp)
add_library(ExtendedShops SHARED ${ES_SOURCES})
set_target_properties(ExtendedShops PROPERTIES PREFIX "" SUFFIX ".asi")
target_include_directories(ExtendedShops PRIVATE src sdk third_party/vise)
target_compile_definitions(ExtendedShops PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00)
target_compile_options(ExtendedShops PRIVATE -fno-strict-aliasing -Wall -Wextra -Wno-unused-parameter
    -Wa,-I${CMAKE_SOURCE_DIR}) # .incbin paths are relative to the repository (install_check_lists.cpp)
target_link_libraries(ExtendedShops PRIVATE minhook windowscodecs ole32 uuid gdi32 winhttp bcrypt winmm)
target_link_options(ExtendedShops PRIVATE -static -static-libgcc -static-libstdc++ -Wl,--kill-at)

enable_testing()
file(STRINGS tests/sources.txt ES_TEST_SOURCES) # the same list as tests/run.sh
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS tests/sources.txt)
add_executable(es_tests ${ES_TEST_SOURCES})
target_include_directories(es_tests PRIVATE src sdk third_party/vise)
target_compile_definitions(es_tests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00)
target_compile_options(es_tests PRIVATE -Wall -Wextra -Wa,-I${CMAKE_SOURCE_DIR})
target_link_libraries(es_tests PRIVATE bcrypt)
target_link_options(es_tests PRIVATE -static)
add_test(NAME es_tests COMMAND es_tests)
