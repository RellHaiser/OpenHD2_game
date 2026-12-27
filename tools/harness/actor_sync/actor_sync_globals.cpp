// Raw storage for the objects the actors only name (their methods the tests use are faked in two_machines.inc and the tests;
// g++ does not put a variable's type in its name).
#include <cstdint>

alignas(16) unsigned char g_actorsModule[0x400];
alignas(16) unsigned char g_temporaryActors[0x400];
alignas(16) unsigned char g_collisionWorld[0x800];
alignas(16) unsigned char g_texts[0x100];
alignas(16) unsigned char g_soundCache[0x100];
alignas(16) unsigned char g_animationCache[0x100];
alignas(16) unsigned char g_modelCache[0x100];
alignas(16) unsigned char g_controls[0x4000];
alignas(16) unsigned char g_sightModule[0x100];
alignas(16) unsigned char g_teamManager[0x1000];
alignas(16) unsigned char g_particlesModule[0x4000];
alignas(16) unsigned char g_scriptModule[0x4000];
