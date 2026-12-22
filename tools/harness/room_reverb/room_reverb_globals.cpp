// Raw storage for the collision world, so its class need not be linked (the ray test is faked in room_reverb_test.cpp;
// g++ does not put a variable's type in its name).
alignas(16) unsigned char g_collisionWorld[0x4000];
