// Raw storage for the object the modules only name (see carry_bodies_globals.cpp).
#include <cstdint>

alignas(16) unsigned char g_actorsModule[0x1000];
uint32_t g_gameRole = 7;                                // GAME_ROLE_LOCAL
