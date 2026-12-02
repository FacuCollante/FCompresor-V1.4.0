cmake_minimum_required(VERSION 3.22)
project(FCompresor VERSION 1.4.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(FCompresor
    VERSION 1.4.0
    PRODUCT_NAME "FCompresor"
    COMPANY_NAME "MiEstudio"
    PLUGIN_MANUFACTURER_CODE Mies
    PLUGIN_CODE Fcmp
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Dynamics)
juce_add_binary_data(FCAssets SOURCES assets/ui.png assets/fullaire.mp3)
target_sources(FCompresor PRIVATE src/Plugin.cpp)
target_compile_definitions(FCompresor PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_USE_MP3AUDIOFORMAT=1)
target_link_libraries(FCompresor PRIVATE FCAssets juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
