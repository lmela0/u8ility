cmake_minimum_required(VERSION 3.14)

project(u8ility VERSION 0.2.0 LANGUAGES CXX)

# header only lib
add_library(u8ility INTERFACE)
add_library(u8ility::u8ility ALIAS u8ility)

# minimum c++20 up to 23
# should be working even with lower versions
# whenever possible, use the highest version available
target_compile_features(u8ility INTERFACE cxx_std_20)
target_include_directories(u8ility INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# option to build tests
option(U8ILITY_BUILD_EXAMPLES "Build the example/test executable" OFF)
if(U8ILITY_BUILD_EXAMPLES)
    add_executable(u8_test main.cpp)
    target_link_libraries(u8_test PRIVATE u8ility::u8ility)
    # on Windows force UTF-8 in console
    if(MSVC)
        target_compile_options(u8_test PRIVATE /utf-8)
    endif()
endif()

include(GNUInstallDirs)
install(TARGETS u8ility EXPORT u8ilityConfig)
install(EXPORT u8ilityConfig
    NAMESPACE u8ility::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/u8ility
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})