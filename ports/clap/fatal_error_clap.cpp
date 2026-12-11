// Fatal Error as a CLAP plugin: the unchanged MPC plugin code (src/FatalError.cpp) run by mpc_clap.h.
#include "mpc_plugin.h"

#undef MPC_PLUGIN_ENTRY
#define MPC_PLUGIN_ENTRY(C) using MpcClapPluginClass = C;   // (no VST2 entry point in the CLAP build)
#include "FatalError.cpp"

#define MPC_CLAP_ID "com.echoscape.fatal-error"
#define MPC_CLAP_NAME "Fatal Error"
#define MPC_CLAP_VENDOR "ECHOSCAPE"
#define MPC_CLAP_URL "https://github.com/Echoscape/FATAL-ERROR-MPC-VST"
#define MPC_CLAP_VERSION "1.2.0"
#define MPC_CLAP_DESCRIPTION "16 one-knob distortions from soft clip to total destruction, loudness-matched, with a Link mode to chain them."
#define MPC_CLAP_EFFECT_FEATURE CLAP_PLUGIN_FEATURE_DISTORTION
#include "mpc_clap.h"
