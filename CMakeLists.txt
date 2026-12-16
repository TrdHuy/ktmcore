cmake_minimum_required(VERSION 3.16)
project(ktmcore LANGUAGES CXX)

add_library(ktmcore STATIC
    src/ktmcore.cpp
    src/serialization/framing.cpp
    src/serialization/protobuf.cpp
)
add_library(ktmcore::ktmcore ALIAS ktmcore)

target_compile_features(ktmcore PUBLIC cxx_std_20)
target_include_directories(ktmcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(ktmcore PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(ktmcore_api_test tests/api_version.cpp)
        target_link_libraries(ktmcore_api_test PRIVATE ktmcore::ktmcore)
        add_test(NAME api_version COMMAND ktmcore_api_test)
        add_executable(ktmcore_framing_test tests/framing.cpp)
        target_link_libraries(ktmcore_framing_test PRIVATE ktmcore::ktmcore)
        add_test(NAME framing COMMAND ktmcore_framing_test)
        add_executable(ktmcore_protobuf_test tests/protobuf.cpp)
        target_link_libraries(ktmcore_protobuf_test PRIVATE ktmcore::ktmcore)
        add_test(NAME protobuf COMMAND ktmcore_protobuf_test)
    endif()
endif()
