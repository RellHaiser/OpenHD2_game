// Raw storage for the modules item_instances.cpp only names, so those classes need not be linked (their methods the
// test uses are faked in weapon_sounds_test.cpp; g++ does not put a variable's type in its name).
#include <cstdint>

alignas(16) unsigned char g_actorsModule[0x1000];
alignas(16) unsigned char g_itemsModule[0x4000];
alignas(16) unsigned char g_particlesModule[0x1000];
alignas(16) unsigned char g_shotManager[0x1000];
alignas(16) unsigned char g_soundCache[0x400];
