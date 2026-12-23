// Raw storage for the objects the knife's code only names (their methods it calls are faked in knife_takedown_test.cpp;
// g++ does not put a variable's type in its name).
#include <cstdint>

alignas(16) unsigned char g_actorsModule[0x1000];
alignas(16) unsigned char g_collisionWorld[0x4000];
alignas(16) unsigned char g_gameProfile[0x4000];
static void *settings;
void *g_mpSettings = &settings;                          // (a reference in the game's headers)
uint32_t g_gameRole = 7;                                // GAME_ROLE_LOCAL
