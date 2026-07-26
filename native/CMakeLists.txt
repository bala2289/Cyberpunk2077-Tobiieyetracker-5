cmake_minimum_required(VERSION 3.20)
project(CyberpunkTobiiNative VERSION 0.2.0 LANGUAGES CXX)

add_library(CyberpunkTobii SHARED src/Main.cpp)
target_compile_features(CyberpunkTobii PRIVATE cxx_std_20)
target_compile_definitions(CyberpunkTobii PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(CyberpunkTobii PRIVATE /W4 /permissive- /EHsc)
target_include_directories(CyberpunkTobii PRIVATE
    ../deps/red4ext.sdk.latest/include
    ../deps/red4ext.sdk.latest/vendor/D3D12MemAlloc
    ../deps/tobii
)
target_link_directories(CyberpunkTobii PRIVATE ../deps/tobii)
target_link_libraries(CyberpunkTobii PRIVATE tobii_stream_engine delayimp)
target_link_options(CyberpunkTobii PRIVATE /DELAYLOAD:tobii_stream_engine.dll)
set_target_properties(CyberpunkTobii PROPERTIES
    OUTPUT_NAME "CyberpunkTobii"
    PREFIX ""
)
