#ifndef DISTRHO_PLUGIN_INFO_H_INCLUDED
#define DISTRHO_PLUGIN_INFO_H_INCLUDED

// Name tags. Never change them after the first release: music programs would see a different plugin.
#define DISTRHO_PLUGIN_BRAND "HLG Audio Labs"
#define DISTRHO_PLUGIN_NAME "Bass Prism Pro"
#define DISTRHO_PLUGIN_URI "urn:mod-cookbook:bass-prism-pro"

// Desktop formats: name tags only (they do not change the sound).
#define DISTRHO_PLUGIN_CLAP_ID "com.hlg-audio-labs.bass-prism-pro"
#define DISTRHO_PLUGIN_CLAP_FEATURES "audio-effect", "distortion", "mono"
#define DISTRHO_PLUGIN_VST3_CATEGORIES "Fx|Distortion|Mono"
#define DISTRHO_PLUGIN_HAS_UI 1
#define DISTRHO_UI_USE_NANOVG 1
#define DISTRHO_UI_USER_RESIZABLE 1
// pedal face: 720 x 507 face units; the window opens at 1.2x and can be resized (keeps its shape)
#define DISTRHO_UI_DEFAULT_WIDTH 864
#define DISTRHO_UI_DEFAULT_HEIGHT 608
#define DISTRHO_PLUGIN_IS_RT_SAFE 1
#define DISTRHO_PLUGIN_NUM_INPUTS 1
#define DISTRHO_PLUGIN_NUM_OUTPUTS 1
#define DISTRHO_PLUGIN_WANT_STATE 1   // the cabinet IR file is a state (a file path)

// Control order. DAWs remember automation by this number, so never insert or reorder: only add at the end,
// after kBypass. (The same order as the MOD version; the LV2 port of control p is 4 + p there.)
enum Parameters {
    kFeed = 0,
    kInGain,
    kGateOn,
    kGateThr,
    kLowMute,
    kLowComp,
    kLowLevel,
    kMidMute,
    kMidDrive,
    kMidLevel,
    kHighMute,
    kHighDrive,
    kHighLevel,
    kLowMidSplit,
    kMidHighSplit,
    kEqOn,
    kEq100,
    kEq250,
    kEq500,
    kEq1000,
    kEq1500,
    kEq5000,
    kCabOn,
    kCabLow,
    kOutput,
    kBypass,
    kParameterCount
};

#endif
