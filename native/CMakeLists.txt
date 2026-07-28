cmake_minimum_required(VERSION 3.20)
project(CyberEye2077 VERSION 0.5.0 LANGUAGES CXX)

add_library(CyberEye2077 SHARED src/Main.cpp)
target_compile_features(CyberEye2077 PRIVATE cxx_std_20)
target_compile_definitions(CyberEye2077 PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(CyberEye2077 PRIVATE /W4 /permissive- /EHsc)
target_include_directories(CyberEye2077 PRIVATE
    ../deps/red4ext.sdk.latest/include
    ../deps/red4ext.sdk.latest/vendor/D3D12MemAlloc
    ../deps/tobii
)
target_link_directories(CyberEye2077 PRIVATE ../deps/tobii)
target_link_libraries(CyberEye2077 PRIVATE tobii_stream_engine delayimp)
target_link_options(CyberEye2077 PRIVATE /DELAYLOAD:tobii_stream_engine.dll)
set_target_properties(CyberEye2077 PROPERTIES
    OUTPUT_NAME "CyberEye2077"
    PREFIX ""
)
