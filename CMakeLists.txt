cmake_minimum_required(VERSION 3.16)
project(ktmcore LANGUAGES CXX)

add_library(ktmcore STATIC src/ktmcore.cpp)
add_library(ktmcore::ktmcore ALIAS ktmcore)

target_compile_features(ktmcore PUBLIC cxx_std_20)
target_include_directories(ktmcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(ktmcore PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
