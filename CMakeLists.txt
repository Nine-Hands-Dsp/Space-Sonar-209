cmake_minimum_required(VERSION 3.22)

# macOS : binaire universel (Apple Silicon + Intel), macOS 10.13 minimum (avant project())
if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "" FORCE)
endif()

project(SpaceSonar209 VERSION 2.0.8)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.15
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(SpaceSonarAssets SOURCES
  fonts/Poppins-Regular.ttf fonts/Poppins-Medium.ttf fonts/Poppins-Bold.ttf fonts/Poppins-Light.ttf
  assets/knob_black_shadow.png assets/knob_black_cap.png assets/knob_black_marker.png assets/knob_black_highlight.png
  assets/v2/front_bg.png assets/v2/glass_presets_1dark.png assets/v2/glass_presets_2light.png assets/v2/glass_vu_in_L_1dark.png
  assets/v2/glass_vu_in_L_2light.png assets/v2/glass_vu_in_R_1dark.png assets/v2/glass_vu_in_R_2light.png assets/v2/glass_vu_needle_1dark.png
  assets/v2/glass_vu_needle_2light.png assets/v2/glass_vu_out_L_1dark.png assets/v2/glass_vu_out_L_2light.png assets/v2/glass_vu_out_R_1dark.png
  assets/v2/glass_vu_out_R_2light.png assets/v2/knob_center.png assets/v2/knob_crown.png assets/v2/knob_indicator.png
  assets/v2/knob_reflect.png assets/v2/led_off.png assets/v2/led_on.png assets/v2/lower_bg.jpg
  assets/v2/needle_shadow.png assets/v2/needle_white.png assets/v2/switch2_L.png assets/v2/switch2_R.png
  assets/v2/switch2small_L.png assets/v2/switch2small_R.png assets/v2/switch3_C.png assets/v2/switch3_L.png
  assets/v2/switch3_R.png assets/v2/toggle_off.png assets/v2/toggle_on.png assets/v2/vu_digital_gradient_15x209.png
  assets/v2/vu_digital_peak_off_13x5.png assets/v2/vu_digital_peak_on_13x5.png)

juce_add_plugin(SpaceSonar209
  VERSION ${PROJECT_VERSION}
  COMPANY_NAME "NINE HANDS | DSP"
  PLUGIN_MANUFACTURER_CODE Wiga
  PLUGIN_CODE WgS9
  FORMATS VST3
  VST3_CATEGORIES Fx Delay Reverb
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  PRODUCT_NAME "Space Sonar 209"
  BUNDLE_ID "com.ninehandsdsp.spacesonar209"
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(SpaceSonar209 PRIVATE PluginProcessor.cpp PluginEditor.cpp)

# verrou de taille de la fenetre du DAW (jamais sous 60 %, jamais au-dela de 150 %)
if(APPLE)
  target_sources(SpaceSonar209 PRIVATE WindowMinSize.mm)
  target_link_libraries(SpaceSonar209 PRIVATE "-framework Cocoa")
else()
  target_sources(SpaceSonar209 PRIVATE WindowMinSize.cpp)
endif()
if(WIN32)
  target_link_libraries(SpaceSonar209 PRIVATE comctl32 user32)
endif()

target_compile_definitions(SpaceSonar209 PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(SpaceSonar209
  PRIVATE
    SpaceSonarAssets
    juce::juce_audio_utils
    juce::juce_dsp
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
