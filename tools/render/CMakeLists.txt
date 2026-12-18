# Outil hors plugin : compile le processeur + la fenetre de Space Sonar 209 sous Linux, verifie le moteur et exporte des captures PNG
cmake_minimum_required(VERSION 3.22)
project(SpaceSonarRender VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
add_subdirectory(${JUCE_DIR} JUCE)
set(W ${CMAKE_CURRENT_SOURCE_DIR}/../..)
file(STRINGS ${W}/CMakeLists.txt SS_PRJ REGEX "^project\\(SpaceSonar209 VERSION")
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" SS_VER "${SS_PRJ}")
juce_add_binary_data(SpaceSonarAssets SOURCES
  ${W}/fonts/Poppins-Regular.ttf ${W}/fonts/Poppins-Medium.ttf ${W}/fonts/Poppins-Bold.ttf ${W}/fonts/Poppins-Light.ttf
  ${W}/assets/knob_black_shadow.png ${W}/assets/knob_black_cap.png ${W}/assets/knob_black_marker.png ${W}/assets/knob_black_highlight.png
  ${W}/assets/v2/front_bg.png ${W}/assets/v2/glass_presets_1dark.png ${W}/assets/v2/glass_presets_2light.png
  ${W}/assets/v2/glass_vu_in_L_1dark.png ${W}/assets/v2/glass_vu_in_L_2light.png ${W}/assets/v2/glass_vu_in_R_1dark.png
  ${W}/assets/v2/glass_vu_in_R_2light.png ${W}/assets/v2/glass_vu_needle_1dark.png ${W}/assets/v2/glass_vu_needle_2light.png
  ${W}/assets/v2/glass_vu_out_L_1dark.png ${W}/assets/v2/glass_vu_out_L_2light.png ${W}/assets/v2/glass_vu_out_R_1dark.png
  ${W}/assets/v2/glass_vu_out_R_2light.png ${W}/assets/v2/knob_center.png ${W}/assets/v2/knob_crown.png
  ${W}/assets/v2/knob_indicator.png ${W}/assets/v2/knob_reflect.png ${W}/assets/v2/led_off.png
  ${W}/assets/v2/led_on.png ${W}/assets/v2/lower_bg.jpg ${W}/assets/v2/needle_shadow.png
  ${W}/assets/v2/needle_white.png ${W}/assets/v2/switch2_L.png ${W}/assets/v2/switch2_R.png
  ${W}/assets/v2/switch2small_L.png ${W}/assets/v2/switch2small_R.png ${W}/assets/v2/switch3_C.png
  ${W}/assets/v2/switch3_L.png ${W}/assets/v2/switch3_R.png ${W}/assets/v2/toggle_off.png
  ${W}/assets/v2/toggle_on.png ${W}/assets/v2/vu_digital_gradient_15x209.png ${W}/assets/v2/vu_digital_peak_off_13x5.png
  ${W}/assets/v2/vu_digital_peak_on_13x5.png)
juce_add_console_app(SpaceSonarRender PRODUCT_NAME "SpaceSonarRender")
target_sources(SpaceSonarRender PRIVATE main.cpp ${W}/PluginProcessor.cpp ${W}/PluginEditor.cpp ${W}/WindowMinSize.cpp)
target_include_directories(SpaceSonarRender PRIVATE ${W})
target_compile_definitions(SpaceSonarRender PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0
  JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XSHM=0 JucePlugin_Name="Space Sonar 209" JucePlugin_VersionString="${SS_VER}"
  JucePlugin_Build_VST3=0 JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(SpaceSonarRender PRIVATE SpaceSonarAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
