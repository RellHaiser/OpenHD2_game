// The script module the render callback reads: raw storage, so its class need not be linked (a variable's symbol carries no type).
alignas(16) unsigned char g_scriptModule[0x1000];
extern unsigned int g_gameRole;
unsigned int g_gameRole = 7;                            // GAME_ROLE_LOCAL
