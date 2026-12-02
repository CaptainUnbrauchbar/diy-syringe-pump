#pragma once
// The interactive simulator (tools/simulator) splits the build into two DLLs: world.dll (these stubs
// and the device models, kept for the whole session) and fw.dll (the firmware, loaded again at every
// simulated reboot). Global objects of the stubs live in world.dll; the firmware imports them.
// Empty for the preview, the tests and the gallery (one executable).
#if defined(SIM_FW_DLL)
#define SIM_DATA __declspec(dllimport)
#elif defined(SIM_WORLD_DLL)
#define SIM_DATA __declspec(dllexport)
#else
#define SIM_DATA
#endif
