// The original's default keys and text styles, as the game's code had them: for test_menu_tables.cpp.

// (key_bindings.cpp) {action, device, key, direction, mode, group, textId, changed}
const S_KeyBinding DEFAULTS_ARROWS[] = {            // 0x006a8eb0
    {0, BINDING_DEVICE_KEYBOARD, 0xC8, 0, 2, 0, 0xAF1, true},
    {1, BINDING_DEVICE_KEYBOARD, 0xD0, 0, 2, 0, 0xAF2, true},
    {2, BINDING_DEVICE_KEYBOARD, 0xCB, 0, 2, 0, 0xAF3, true},
    {3, BINDING_DEVICE_KEYBOARD, 0xCD, 0, 2, 0, 0xAF4, true},
    {5, BINDING_DEVICE_MOUSE, 0x300, 1, 2, 0, 0xAF5, true},
    {4, BINDING_DEVICE_MOUSE, 0x300, 2, 2, 0, 0xAF6, true},
    {10, BINDING_DEVICE_KEYBOARD, 0xD3, 0, 2, 0, 0xAF7, true},
    {11, BINDING_DEVICE_KEYBOARD, 0xD1, 0, 2, 0, 0xAF8, true},
    {12, BINDING_DEVICE_KEYBOARD, 0x24, 0, 2, 0, 0xAF9, true},
    {17, BINDING_DEVICE_KEYBOARD, 0xC7, 0, 2, 0, 0xAFA, true},
    {8, BINDING_DEVICE_KEYBOARD, 0x9D, 0, 2, 0, 0xAFB, true},
    {9, BINDING_DEVICE_KEYBOARD, 0x36, 0, 2, 0, 0xAFC, true},
    {6, BINDING_DEVICE_MOUSE, 0x1, 0, 2, 1, 0xB05, true},
    {7, BINDING_DEVICE_KEYBOARD, 0xCF, 0, 2, 1, 0xB06, true},
    {16, BINDING_DEVICE_KEYBOARD, 0x22, 0, 2, 1, 0xB07, true},
    {13, BINDING_DEVICE_KEYBOARD, 0x1C, 0, 2, 1, 0xB08, true},
    {32, BINDING_DEVICE_KEYBOARD, 0x1A, 0, 2, 1, 0xB09, true},
    {33, BINDING_DEVICE_KEYBOARD, 0x1B, 0, 2, 1, 0xB0A, true},
    {34, BINDING_DEVICE_KEYBOARD, 0xE, 0, 2, 1, 0xB0B, true},
    {19, BINDING_DEVICE_MOUSE, 0x2, 0, 1, 2, 0xB19, true},
    {20, BINDING_DEVICE_MOUSE, 0x4, 0, 1, 2, 0xB1A, true},
    {21, BINDING_DEVICE_KEYBOARD, 0x1F, 0, 1, 2, 0xB1B, true},
    {22, BINDING_DEVICE_KEYBOARD, 0x39, 0, 1, 2, 0xB1C, true},
    {62, BINDING_DEVICE_KEYBOARD, 0x19, 0, 2, 2, 0xB28, true},
    {23, BINDING_DEVICE_KEYBOARD, 0x2F, 0, 2, 2, 0xB1D, true},
    {24, BINDING_DEVICE_KEYBOARD, 0x32, 0, 1, 2, 0xB1E, true},
    {25, BINDING_DEVICE_KEYBOARD, 0x17, 0, 1, 2, 0xB1F, true},
    {31, BINDING_DEVICE_KEYBOARD, 0x19, 0, 1, 2, 0xB20, true},
    {15, BINDING_DEVICE_KEYBOARD, 0x30, 0, 2, 2, 0xB21, true},
    {26, BINDING_DEVICE_KEYBOARD, 0x2E, 0, 2, 2, 0xB23, true},
    {27, BINDING_DEVICE_KEYBOARD, 0x29, 0, 1, 2, 0xB24, true},
    {28, BINDING_DEVICE_KEYBOARD, 0x14, 0, 1, 2, 0xB25, true},
    {29, BINDING_DEVICE_KEYBOARD, 0x15, 0, 1, 2, 0xB26, true},
    {18, BINDING_DEVICE_KEYBOARD, 0x38, 0, 2, 2, 0xB27, true},
    {30, BINDING_DEVICE_KEYBOARD, 0xF, 0, 1, 3, 0xB2D, true},
    {35, BINDING_DEVICE_KEYBOARD, 0x2, 0, 1, 3, 0xB2E, true},
    {36, BINDING_DEVICE_KEYBOARD, 0x3, 0, 1, 3, 0xB2F, true},
    {37, BINDING_DEVICE_KEYBOARD, 0x4, 0, 1, 3, 0xB30, true},
    {38, BINDING_DEVICE_KEYBOARD, 0x5, 0, 1, 3, 0xB31, true},
    {39, BINDING_DEVICE_KEYBOARD, 0x52, 0, 2, 3, 0xB32, true},
    {40, BINDING_DEVICE_KEYBOARD, 0x4F, 0, 2, 3, 0xB33, true},
    {41, BINDING_DEVICE_KEYBOARD, 0x50, 0, 2, 3, 0xB34, true},
    {42, BINDING_DEVICE_KEYBOARD, 0x51, 0, 2, 3, 0xB35, true},
    {43, BINDING_DEVICE_KEYBOARD, 0x4B, 0, 2, 3, 0xB36, true},
    {44, BINDING_DEVICE_KEYBOARD, 0x4C, 0, 2, 3, 0xB37, true},
    {45, BINDING_DEVICE_KEYBOARD, 0x4D, 0, 2, 3, 0xB38, true},
    {47, BINDING_DEVICE_KEYBOARD, 0x3E, 0, 1, -1, -1, true},
    {48, BINDING_DEVICE_KEYBOARD, 0x42, 0, 1, -1, -1, true},
    {46, BINDING_DEVICE_KEYBOARD, 0x1, 0, 1, -1, -1, true},
    {50, BINDING_DEVICE_KEYBOARD, 0x1D, 0, 1, -1, -1, true},
    {49, BINDING_DEVICE_KEYBOARD, 0x36, 0, 1, -1, -1, true},
    {51, BINDING_DEVICE_KEYBOARD, 0x38, 0, 1, -1, -1, true},
    {52, BINDING_DEVICE_MOUSE, 0x100, 0, 1, -1, -1, true},
    {53, BINDING_DEVICE_MOUSE, 0x200, 0, 1, -1, -1, true},
    {54, BINDING_DEVICE_MOUSE, 0x300, 0, 1, -1, -1, true},
    {55, BINDING_DEVICE_MOUSE, 0x1, 0, 1, -1, -1, true},
    {56, BINDING_DEVICE_MOUSE, 0x2, 0, 1, -1, -1, true},
    {57, BINDING_DEVICE_MOUSE, 0x4, 0, 1, -1, -1, true},
    {58, BINDING_DEVICE_KEYBOARD, 0x3B, 0, 1, -1, -1, true},
    {59, BINDING_DEVICE_KEYBOARD, 0xD2, 0, 1, -1, -1, true},
    {60, BINDING_DEVICE_KEYBOARD, 0xC9, 0, 1, -1, -1, true},
    {61, BINDING_DEVICE_KEYBOARD, 0x1D, 0, 1, -1, -1, true},
    {0, BINDING_DEVICE_KEYBOARD, 0x22, 0, 3, 4, 0x1CFC, true},
    {1, BINDING_DEVICE_KEYBOARD, 0x23, 0, 3, 4, 0x1CFD, true},
    {2, BINDING_DEVICE_KEYBOARD, 0x24, 0, 3, 4, 0x1CFE, true},
    {3, BINDING_DEVICE_KEYBOARD, 0x20, 0, 3, 4, 0x1CFF, true},
    {4, BINDING_DEVICE_KEYBOARD, 0x1F, 0, 3, 4, 0x1D00, true},
    {5, BINDING_DEVICE_KEYBOARD, 0x1E, 0, 3, 4, 0x1D01, true},
    {6, BINDING_DEVICE_KEYBOARD, 0x10, 0, 3, 4, 0x1D02, true},
    {7, BINDING_DEVICE_KEYBOARD, 0x11, 0, 3, 4, 0x1D03, true},
    {8, BINDING_DEVICE_KEYBOARD, 0x12, 0, 3, 4, 0x1D04, true},
    {9, BINDING_DEVICE_KEYBOARD, 0x13, 0, 3, 4, 0x1D05, true},
    {10, BINDING_DEVICE_KEYBOARD, 0x2C, 0, 3, 4, 0x1D06, true},
    {11, BINDING_DEVICE_KEYBOARD, 0x2D, 0, 3, 4, 0x1D07, true},
    {12, BINDING_DEVICE_KEYBOARD, 0x2E, 0, 3, 4, 0x1D08, true},
    {13, BINDING_DEVICE_KEYBOARD, 0x52, 0, 3, 4, 0x1D09, true},
    {15, BINDING_DEVICE_KEYBOARD, 0x53, 0, 3, 4, 0x1D0A, true},
    {16, BINDING_DEVICE_KEYBOARD, 0xB5, 0, 3, 4, 0x1D0B, true},
    {17, BINDING_DEVICE_KEYBOARD, 0x37, 0, 3, 4, 0x1D0C, true},
    {18, BINDING_DEVICE_KEYBOARD, 0xC8, 0, 3, 4, 0x1D0D, true},
    {32, BINDING_DEVICE_KEYBOARD, 0xD0, 0, 3, 4, 0x1D0E, true},
    {33, BINDING_DEVICE_KEYBOARD, 0xCB, 0, 3, 4, 0x1D0F, true},
    {34, BINDING_DEVICE_KEYBOARD, 0xCD, 0, 3, 4, 0x1D10, true},
    {39, BINDING_DEVICE_KEYBOARD, 0xC9, 0, 3, 4, 0x1D11, true},
    {40, BINDING_DEVICE_KEYBOARD, 0xD1, 0, 3, 4, 0x1D12, true},
    {41, BINDING_DEVICE_KEYBOARD, 0x1D, 0, 3, 4, 0x1D13, true},
    {42, BINDING_DEVICE_KEYBOARD, 0x4B, 0, 3, 4, 0x1D14, true},
    {43, BINDING_DEVICE_KEYBOARD, 0x4D, 0, 3, 4, 0x1D15, true},
    {44, BINDING_DEVICE_KEYBOARD, 0x48, 0, 3, 4, 0x1D16, true},
    {45, BINDING_DEVICE_KEYBOARD, 0x50, 0, 3, 4, 0x1D17, true},
    {62, BINDING_DEVICE_KEYBOARD, 0x4E, 0, 3, 4, 0x1D18, true},
    {63, BINDING_DEVICE_KEYBOARD, 0x4A, 0, 3, 4, 0x1D19, true},
};
const S_KeyBinding DEFAULTS_WASD[] = {              // 0x006aa340
    {0, BINDING_DEVICE_KEYBOARD, 0x11, 0, 2, 0, 0xAF1, true},
    {1, BINDING_DEVICE_KEYBOARD, 0x1F, 0, 2, 0, 0xAF2, true},
    {2, BINDING_DEVICE_KEYBOARD, 0x1E, 0, 2, 0, 0xAF3, true},
    {3, BINDING_DEVICE_KEYBOARD, 0x20, 0, 2, 0, 0xAF4, true},
    {5, BINDING_DEVICE_MOUSE, 0x300, 1, 2, 0, 0xAF5, true},
    {4, BINDING_DEVICE_MOUSE, 0x300, 2, 2, 0, 0xAF6, true},
    {10, BINDING_DEVICE_KEYBOARD, 0x10, 0, 2, 0, 0xAF7, true},
    {11, BINDING_DEVICE_KEYBOARD, 0x12, 0, 2, 0, 0xAF8, true},
    {12, BINDING_DEVICE_MOUSE, 0x4, 0, 2, 0, 0xAF9, true},
    {17, BINDING_DEVICE_KEYBOARD, 0x2D, 0, 2, 0, 0xAFA, true},
    {8, BINDING_DEVICE_KEYBOARD, 0x2A, 0, 2, 0, 0xAFB, true},
    {9, BINDING_DEVICE_KEYBOARD, 0x1D, 0, 2, 0, 0xAFC, true},
    {6, BINDING_DEVICE_MOUSE, 0x1, 0, 2, 1, 0xB05, true},
    {7, BINDING_DEVICE_MOUSE, 0x2, 0, 2, 1, 0xB06, true},
    {16, BINDING_DEVICE_KEYBOARD, 0x22, 0, 2, 1, 0xB07, true},
    {13, BINDING_DEVICE_KEYBOARD, 0x13, 0, 2, 1, 0xB08, true},
    {32, BINDING_DEVICE_KEYBOARD, 0x2C, 0, 2, 1, 0xB09, true},
    {33, BINDING_DEVICE_KEYBOARD, 0x38, 0, 2, 1, 0xB0A, true},
    {34, BINDING_DEVICE_KEYBOARD, 0xE, 0, 2, 1, 0xB0B, true},
    {19, BINDING_DEVICE_KEYBOARD, 0x39, 0, 1, 2, 0xB19, true},
    {20, BINDING_DEVICE_KEYBOARD, 0x28, 0, 1, 2, 0xB1A, true},
    {21, BINDING_DEVICE_KEYBOARD, 0x33, 0, 1, 2, 0xB1B, true},
    {22, BINDING_DEVICE_KEYBOARD, 0x3A, 0, 1, 2, 0xB1C, true},
    {62, BINDING_DEVICE_KEYBOARD, 0x19, 0, 2, 2, 0xB28, true},
    {23, BINDING_DEVICE_KEYBOARD, 0x2F, 0, 2, 2, 0xB1D, true},
    {24, BINDING_DEVICE_KEYBOARD, 0x32, 0, 1, 2, 0xB1E, true},
    {25, BINDING_DEVICE_KEYBOARD, 0x17, 0, 1, 2, 0xB1F, true},
    {31, BINDING_DEVICE_KEYBOARD, 0x19, 0, 1, 2, 0xB20, true},
    {15, BINDING_DEVICE_KEYBOARD, 0x30, 0, 2, 2, 0xB21, true},
    {26, BINDING_DEVICE_KEYBOARD, 0x2E, 0, 2, 2, 0xB23, true},
    {27, BINDING_DEVICE_KEYBOARD, 0x29, 0, 1, 2, 0xB24, true},
    {28, BINDING_DEVICE_KEYBOARD, 0x14, 0, 1, 2, 0xB25, true},
    {29, BINDING_DEVICE_KEYBOARD, 0x15, 0, 1, 2, 0xB26, true},
    {18, BINDING_DEVICE_KEYBOARD, 0xB8, 0, 2, 2, 0xB27, true},
    {30, BINDING_DEVICE_KEYBOARD, 0xF, 0, 1, 3, 0xB2D, true},
    {35, BINDING_DEVICE_KEYBOARD, 0x2, 0, 1, 3, 0xB2E, true},
    {36, BINDING_DEVICE_KEYBOARD, 0x3, 0, 1, 3, 0xB2F, true},
    {37, BINDING_DEVICE_KEYBOARD, 0x4, 0, 1, 3, 0xB30, true},
    {38, BINDING_DEVICE_KEYBOARD, 0x5, 0, 1, 3, 0xB31, true},
    {39, BINDING_DEVICE_KEYBOARD, 0x52, 0, 2, 3, 0xB32, true},
    {40, BINDING_DEVICE_KEYBOARD, 0x4F, 0, 2, 3, 0xB33, true},
    {41, BINDING_DEVICE_KEYBOARD, 0x50, 0, 2, 3, 0xB34, true},
    {42, BINDING_DEVICE_KEYBOARD, 0x51, 0, 2, 3, 0xB35, true},
    {43, BINDING_DEVICE_KEYBOARD, 0x4B, 0, 2, 3, 0xB36, true},
    {44, BINDING_DEVICE_KEYBOARD, 0x4C, 0, 2, 3, 0xB37, true},
    {45, BINDING_DEVICE_KEYBOARD, 0x4D, 0, 2, 3, 0xB38, true},
    {47, BINDING_DEVICE_KEYBOARD, 0x3E, 0, 1, -1, -1, true},
    {48, BINDING_DEVICE_KEYBOARD, 0x42, 0, 1, -1, -1, true},
    {46, BINDING_DEVICE_KEYBOARD, 0x1, 0, 1, -1, -1, true},
    {50, BINDING_DEVICE_KEYBOARD, 0x1D, 0, 1, -1, -1, true},
    {49, BINDING_DEVICE_KEYBOARD, 0x36, 0, 1, -1, -1, true},
    {51, BINDING_DEVICE_KEYBOARD, 0x38, 0, 1, -1, -1, true},
    {52, BINDING_DEVICE_MOUSE, 0x100, 0, 1, -1, -1, true},
    {53, BINDING_DEVICE_MOUSE, 0x200, 0, 1, -1, -1, true},
    {54, BINDING_DEVICE_MOUSE, 0x300, 0, 1, -1, -1, true},
    {55, BINDING_DEVICE_MOUSE, 0x1, 0, 1, -1, -1, true},
    {56, BINDING_DEVICE_MOUSE, 0x2, 0, 1, -1, -1, true},
    {57, BINDING_DEVICE_MOUSE, 0x4, 0, 1, -1, -1, true},
    {58, BINDING_DEVICE_KEYBOARD, 0x3B, 0, 1, -1, -1, true},
    {59, BINDING_DEVICE_KEYBOARD, 0xD2, 0, 1, -1, -1, true},
    {60, BINDING_DEVICE_KEYBOARD, 0xC9, 0, 1, -1, -1, true},
    {61, BINDING_DEVICE_KEYBOARD, 0x9D, 0, 1, -1, -1, true},
    {0, BINDING_DEVICE_KEYBOARD, 0x22, 0, 3, 4, 0x1CFC, true},
    {1, BINDING_DEVICE_KEYBOARD, 0x2F, 0, 3, 4, 0x1CFD, true},
    {2, BINDING_DEVICE_KEYBOARD, 0x30, 0, 3, 4, 0x1CFE, true},
    {3, BINDING_DEVICE_KEYBOARD, 0x10, 0, 3, 4, 0x1CFF, true},
    {4, BINDING_DEVICE_KEYBOARD, 0x11, 0, 3, 4, 0x1D00, true},
    {5, BINDING_DEVICE_KEYBOARD, 0x12, 0, 3, 4, 0x1D01, true},
    {6, BINDING_DEVICE_KEYBOARD, 0x1E, 0, 3, 4, 0x1D02, true},
    {7, BINDING_DEVICE_KEYBOARD, 0x1F, 0, 3, 4, 0x1D03, true},
    {8, BINDING_DEVICE_KEYBOARD, 0x20, 0, 3, 4, 0x1D04, true},
    {9, BINDING_DEVICE_KEYBOARD, 0x21, 0, 3, 4, 0x1D05, true},
    {10, BINDING_DEVICE_KEYBOARD, 0x2E, 0, 3, 4, 0x1D06, true},
    {11, BINDING_DEVICE_KEYBOARD, 0x2D, 0, 3, 4, 0x1D07, true},
    {12, BINDING_DEVICE_KEYBOARD, 0x2C, 0, 3, 4, 0x1D08, true},
    {13, BINDING_DEVICE_KEYBOARD, 0xE, 0, 3, 4, 0x1D09, true},
    {15, BINDING_DEVICE_KEYBOARD, 0xD3, 0, 3, 4, 0x1D0A, true},
    {16, BINDING_DEVICE_KEYBOARD, 0xB5, 0, 3, 4, 0x1D0B, true},
    {17, BINDING_DEVICE_KEYBOARD, 0x37, 0, 3, 4, 0x1D0C, true},
    {18, BINDING_DEVICE_KEYBOARD, 0xC8, 0, 3, 4, 0x1D0D, true},
    {32, BINDING_DEVICE_KEYBOARD, 0xD0, 0, 3, 4, 0x1D0E, true},
    {33, BINDING_DEVICE_KEYBOARD, 0xCB, 0, 3, 4, 0x1D0F, true},
    {34, BINDING_DEVICE_KEYBOARD, 0xCD, 0, 3, 4, 0x1D10, true},
    {39, BINDING_DEVICE_KEYBOARD, 0xC9, 0, 3, 4, 0x1D11, true},
    {40, BINDING_DEVICE_KEYBOARD, 0xD1, 0, 3, 4, 0x1D12, true},
    {41, BINDING_DEVICE_KEYBOARD, 0x9D, 0, 3, 4, 0x1D13, true},
    {42, BINDING_DEVICE_KEYBOARD, 0x4B, 0, 3, 4, 0x1D14, true},
    {43, BINDING_DEVICE_KEYBOARD, 0x4D, 0, 3, 4, 0x1D15, true},
    {44, BINDING_DEVICE_KEYBOARD, 0x48, 0, 3, 4, 0x1D16, true},
    {45, BINDING_DEVICE_KEYBOARD, 0x50, 0, 3, 4, 0x1D17, true},
    {62, BINDING_DEVICE_KEYBOARD, 0x4E, 0, 3, 4, 0x1D18, true},
    {63, BINDING_DEVICE_KEYBOARD, 0x4A, 0, 3, 4, 0x1D19, true},
};

// (text_style.cpp) font, colour, size, width, x, y, below, above, unknown20, align, valign, joins, wraps, flags30.
const S_TextStyleDesc DEFAULT_STYLES[] = {
    {2, 0xFF000000, 0.04f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 2, 0, 0, 0x4},   // 0
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 4, 1, 1, 1, 0x0},   // 1
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 0, 1, 0x0},   // 2
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 4, 1, 0, 1, 0x0},   // 3
    {2, 0xFF000000, 0.045f, 0.0f, -1.0f, -1.0f, 0.0f, 0.015f, 0, 1, 1, 0, 0, 0x20},   // 4
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 4, 1, 0, 1, 0x0},   // 5
    {3, 0xFF000000, 0.019f, 0.0f, -1.0f, -1.0f, 0.0f, 0.015f, 0, 3, 3, 0, 0, 0x0},   // 6
    {2, 0xFF000000, 0.03f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 2, 0, 0, 0x0},   // 7
    {3, 0xFFFFFFFF, 0.035f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 1, 0x0},   // 8
    {3, 0xFF000000, 0.025f, 0.0f, 0.15f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 0, 0, 0x10},   // 9
    {2, 0xFF000000, 0.05f, 0.0f, -1.0f, -1.0f, 0.01f, 0.0f, 0, 3, 3, 0, 0, 0x0},   // 10
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 2, 0, 0, 0x0},   // 11
    {2, 0xFF000000, 0.04f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 2, 0, 0, 0x0},   // 12
    {2, 0xFF000000, 0.04f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 2, 0, 0, 0x0},   // 13
    {2, 0xFF000000, 0.04f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 2, 2, 0, 0, 0x4},   // 14
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 1, 0x0},   // 15
    {3, 0xFF000000, 0.019f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 0, 1, 0x0},   // 16
    {3, 0xFF000000, 0.019f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 0, 0, 0x0},   // 17
    {3, 0xFF000000, 0.019f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 3, 3, 0, 0, 0x0},   // 18
    {2, 0xFF000000, 0.04f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 0, 0, 0x0},   // 19
    {2, 0xA0000000, 0.04f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 2, 2, 0, 0, 0x0},   // 20
    {3, 0xFF0000FF, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 0, 0, 0x0},   // 21
    {3, 0xA0000000, 0.019f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 2, 2, 0, 0, 0x0},   // 22
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 3, 2, 0, 0, 0x0},   // 23
    {2, 0xFF000000, 0.04f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 2, 0, 1, 0x0},   // 24
    {2, 0xFF000000, 0.03f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 2, 0, 1, 0x0},   // 25
    {2, 0xFFFFFFFF, 0.04f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 1, 0x0},   // 26
    {3, 0xA0000000, 0.019f, 0.0f, 0.01f, 0.5f, 0.0f, 0.0f, 0, 1, 2, 0, 0, 0x0},   // 27
    {3, 0xA0000000, 0.019f, 0.0f, 0.5f, 0.5f, 0.0f, 0.0f, 0, 2, 2, 0, 0, 0x0},   // 28
    {3, 0xA0000000, 0.019f, 0.0f, 0.99f, 0.5f, 0.0f, 0.0f, 0, 3, 2, 0, 0, 0x0},   // 29
    {2, 0xFF000000, 0.04f, 0.22f, 0.095f, 0.5f, 0.0f, 0.0f, 0, 1, 2, 1, 0, 0x8},   // 30
    {2, 0xFF000000, 0.04f, 0.13f, 0.4f, 0.5f, 0.0f, 0.0f, 0, 1, 2, 1, 0, 0x0},   // 31
    {2, 0xFF000000, 0.04f, 0.14f, 0.75f, 0.5f, 0.0f, 0.0f, 0, 3, 2, 1, 0, 0x0},   // 32
    {2, 0xFF000000, 0.04f, 0.07f, 0.84f, 0.5f, 0.0f, 0.0f, 0, 3, 2, 1, 0, 0x0},   // 33
    {2, 0xFF000000, 0.04f, 0.1f, 0.99f, 0.5f, 0.0f, 0.0f, 0, 3, 2, 1, 0, 0x0},   // 34
    {2, 0xFF000000, 0.04f, 0.25f, 0.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 35
    {2, 0xFF000000, 0.04f, 0.08f, 0.6f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 36
    {2, 0xFF000000, 0.04f, 0.08f, 0.98f, -1.0f, 0.0f, 0.0f, 0, 3, 1, 1, 0, 0x10},   // 37
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 3, 0, 0, 0x0},   // 38
    {3, 0xFF0000FF, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 3, 0, 0, 0x0},   // 39
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 3, 0, 0, 0x0},   // 40
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 1, 0x0},   // 41
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 1, 0x0},   // 42
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 2, 1, 0, 0x0},   // 43
    {3, 0xFFA00000, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 2, 1, 0, 0x0},   // 44
    {3, 0xFF000000, 0.02f, 0.0f, 0.05f, -1.0f, 0.0f, 0.0f, 0, 1, 2, 1, 1, 0x0},   // 45
    {3, 0xFF000000, 0.022f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 2, 0, 0, 0x0},   // 46
    {3, 0xFF000000, 0.022f, 0.0f, -1.0f, -1.0f, 0.005f, 0.005f, 0, 1, 1, 1, 0, 0x0},   // 47
    {3, 0xFF000000, 0.022f, 0.0f, -1.0f, -1.0f, 0.005f, 0.005f, 0, 1, 1, 1, 0, 0x0},   // 48
    {3, 0x60000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.005f, 0.008f, 0, 1, 1, 1, 0, 0x8},   // 49
    {3, 0xFF000000, 0.021f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x8},   // 50
    {3, 0xFF000000, 0.021f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x0},   // 51
    {3, 0x60000000, 0.021f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x0},   // 52
    {3, 0xFFFF0000, 0.021f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x0},   // 53
    {3, 0xFF000000, 0.015f, 0.0f, 0.05f, 0.59f, 0.0f, 0.0f, 0, 1, 1, 0, 0, 0x0},   // 54
    {3, 0xFF000000, 0.025f, 0.0f, 0.2f, 0.45f, 0.0f, 0.005f, 0, 1, 1, 0, 0, 0x0},   // 55
    {3, 0xFF000000, 0.018f, 0.0f, 0.95f, 0.44f, 0.0f, 0.005f, 0, 3, 1, 0, 0, 0x0},   // 56
    {3, 0xFF000000, 0.018f, 0.0f, 0.95f, 0.165f, 0.0f, 0.005f, 0, 3, 1, 0, 0, 0x0},   // 57
    {3, 0xFF000000, 0.018f, 0.0f, 0.05f, 0.8f, 0.0f, 0.005f, 0, 1, 1, 0, 0, 0x0},   // 58
    {3, 0xFF0F0F0F, 0.017f, 0.0f, 0.05f, 0.99f, 0.0f, 0.005f, 0, 1, 1, 0, 0, 0x0},   // 59
    {3, 0xFF000000, 0.016f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 3, 1, 0, 0, 0x0},   // 60
    {3, 0xA0F0F0F0, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 2, 3, 0, 0, 0x0},   // 61
    {3, 0xFF000000, 0.015f, 0.0f, 0.95f, 0.59f, 0.0f, 0.0f, 0, 3, 1, 0, 0, 0x0},   // 62
    {3, 0xFFFFFFFF, 0.045f, 0.0f, 0.5f, 0.5f, 0.0f, 0.0f, 0, 2, 2, 0, 0, 0x0},   // 63
    {3, 0xFFFFFFFF, 0.045f, 0.0f, 0.5f, 0.3f, 0.0f, 0.0f, 0, 2, 2, 0, 0, 0x0},   // 64
    {3, 0xFFFFFFFF, 0.04f, 0.0f, 0.5f, 0.8f, 0.0f, 0.0f, 0, 2, 2, 0, 0, 0x0},   // 65
    {3, 0xA0F0F0F0, 0.02f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 2, 2, 0, 0, 0x0},   // 66
    {3, 0xFF000000, 0.03f, 0.0f, 0.3f, 0.5f, 0.0f, 0.0f, 0, 1, 1, 0, 0, 0x0},   // 67
    {3, 0xFF000000, 0.03f, 0.0f, 0.7f, 0.5f, 0.0f, 0.0f, 0, 3, 1, 0, 0, 0x0},   // 68
    {3, 0xFF000000, 0.025f, 0.0f, 0.2f, 0.65f, 0.0f, 0.0f, 0, 1, 3, 0, 0, 0x0},   // 69
    {3, 0xFF000000, 0.025f, 0.0f, 0.9f, 0.65f, 0.0f, 0.0f, 0, 3, 3, 0, 0, 0x0},   // 70
    {3, 0xFFFFFFFF, 0.02f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 1, 3, 0, 0, 0x0},   // 71
    {3, 0xFF000000, 0.024f, 0.0f, 0.98f, 0.99f, 0.0f, 0.0f, 0, 3, 1, 0, 0, 0x0},   // 72
    {3, 0xFF000000, 0.032f, 0.0f, 0.98f, 0.9f, 0.0f, 0.0f, 0, 3, 1, 0, 0, 0x0},   // 73
    {3, 0xA0FFFF00, 0.032f, 0.0f, 0.5f, 0.87f, 0.0f, 0.0f, 0, 2, 1, 0, 0, 0x0},   // 74
    {3, 0xFF000000, 0.018f, 0.0f, 0.95f, 0.95f, 0.0f, 0.0f, 0, 3, 1, 0, 0, 0x0},   // 75
    {3, 0xFF0000FF, 0.018f, 0.0f, 0.01f, 0.5f, 0.0f, 0.0f, 0, 1, 2, 0, 0, 0x0},   // 76
    {3, 0xFFFF0000, 0.018f, 0.0f, 0.01f, 0.5f, 0.0f, 0.0f, 0, 1, 2, 0, 0, 0x0},   // 77
    {3, 0xFFFF0000, 0.03f, 0.0f, 0.5f, 0.01f, 0.0f, 0.0f, 0, 2, 3, 0, 0, 0x0},   // 78
    {2, 0xFF000000, 0.05f, 0.0f, -1.0f, -1.0f, 0.015f, 0.0f, 0, 3, 3, 0, 0, 0x0},   // 79
    {2, 0xFF000000, 0.045f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 2, 2, 0, 0, 0x0},   // 80
    {3, 0xFF000000, 0.022f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 0, 0, 0x0},   // 81
    {3, 0xFF000000, 0.022f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 1, 0x0},   // 82
    {3, 0xFF000000, 0.022f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 0, 0, 0x0},   // 83
    {3, 0xFF000000, 0.022f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 4, 1, 1, 1, 0x0},   // 84
    {4, 0xFFFFFFFF, 0.012f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 1, 0x88},   // 85
    {3, 0xFF000000, 0.02f, 0.0f, -1.0f, -1.0f, 0.005f, 0.01f, 0, 1, 1, 0, 0, 0x0},   // 86
    {3, 0xFF000000, 0.019f, 0.16f, 0.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 87
    {3, 0xFF000000, 0.019f, 0.0f, 0.4f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 88
    {2, 0xFF000000, 0.05f, 0.0f, -1.0f, -1.0f, 0.01f, 0.0f, 0, 1, 3, 0, 0, 0x0},   // 89
};
// (interface_info.cpp)
const S_TextStyleDesc STYLE_TABLE[73] = {
    {2, 0xFF000000, 0.04f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 1, 0x8},   // 0
    {3, 0xFF000000, 0.02f, 0.6f, 0.05f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 1, 0x18},   // 1
    {3, 0xFF000000, 0.02f, 0.0f, 0.75f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 2
    {3, 0xFF000000, 0.025f, 0.18f, 0.1f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 3
    {3, 0xFF000000, 0.025f, 0.06f, 0.54f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 4
    {3, 0xFF000000, 0.025f, 0.06f, 0.66f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 5
    {3, 0xFF000000, 0.025f, 0.06f, 0.78f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 6
    {3, 0xFF000000, 0.025f, 0.06f, 0.9f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 7
    {3, 0xFF000000, 0.02f, 0.18f, 0.1f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 8
    {3, 0xFF000000, 0.02f, 0.04f, 0.54f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 9
    {3, 0xFF000000, 0.02f, 0.04f, 0.66f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 10
    {3, 0xFF000000, 0.02f, 0.05f, 0.78f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 11
    {3, 0xFF000000, 0.02f, 0.04f, 0.9f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 12
    {3, 0xFF000000, 0.022f, 0.16f, 0.05f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 13
    {3, 0xFF000000, 0.022f, 0.06f, 0.27f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 14
    {3, 0xFF000000, 0.022f, 0.06f, 0.34f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 15
    {3, 0xFF000000, 0.022f, 0.06f, 0.41f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 16
    {3, 0xFF000000, 0.022f, 0.06f, 0.47f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 17
    {3, 0xFF000000, 0.022f, 0.16f, 0.55f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 18
    {3, 0xFF000000, 0.022f, 0.06f, 0.77f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 19
    {3, 0xFF000000, 0.022f, 0.06f, 0.84f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 20
    {3, 0xFF000000, 0.022f, 0.06f, 0.91f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 21
    {3, 0xFF000000, 0.022f, 0.06f, 0.97f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 22
    {3, 0xFF000000, 0.03f, 0.3f, 0.05f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 23
    {3, 0xFF000000, 0.02f, 0.15f, 0.07f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 24
    {3, 0xFF000000, 0.02f, 0.04f, 0.27f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 25
    {3, 0xFF000000, 0.02f, 0.04f, 0.34f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 26
    {3, 0xFF000000, 0.02f, 0.04f, 0.41f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 27
    {3, 0xFF000000, 0.02f, 0.04f, 0.47f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 28
    {3, 0xFF000000, 0.03f, 0.3f, 0.55f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 29
    {3, 0xFF000000, 0.02f, 0.15f, 0.57f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 30
    {3, 0xFF000000, 0.02f, 0.04f, 0.77f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 31
    {3, 0xFF000000, 0.02f, 0.04f, 0.84f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 32
    {3, 0xFF000000, 0.02f, 0.04f, 0.91f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 33
    {3, 0xFF000000, 0.02f, 0.04f, 0.97f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 34
    {3, 0x88000000, 0.02f, 0.15f, 0.07f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 35
    {3, 0x88000000, 0.02f, 0.04f, 0.27f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 36
    {3, 0x88000000, 0.02f, 0.04f, 0.34f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 37
    {3, 0x88000000, 0.02f, 0.04f, 0.41f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 38
    {3, 0x88000000, 0.02f, 0.04f, 0.47f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 39
    {3, 0x88000000, 0.02f, 0.15f, 0.57f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 40
    {3, 0x88000000, 0.02f, 0.04f, 0.77f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 41
    {3, 0x88000000, 0.02f, 0.04f, 0.84f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 42
    {3, 0x88000000, 0.02f, 0.04f, 0.91f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 43
    {3, 0x88000000, 0.02f, 0.04f, 0.97f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 44
    {3, 0xFF000000, 0.03f, 0.3f, 0.485f, -1.0f, 0.0f, 0.0f, 0, 3, 1, 1, 0, 0x10},   // 45
    {3, 0xFF000000, 0.03f, 0.3f, 0.985f, -1.0f, 0.0f, 0.0f, 0, 3, 1, 1, 0, 0x10},   // 46
    {3, 0xFF000000, 0.02f, 0.38f, 0.05f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 47
    {3, 0xFF000000, 0.02f, 0.38f, 0.55f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 48
    {3, 0x88000000, 0.02f, 0.18f, 0.1f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 49
    {3, 0x88000000, 0.02f, 0.04f, 0.54f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 50
    {3, 0x88000000, 0.02f, 0.04f, 0.66f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 51
    {3, 0x88000000, 0.02f, 0.05f, 0.78f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 52
    {3, 0x88000000, 0.02f, 0.04f, 0.9f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 0, 0x10},   // 53
    {3, 0xFF000000, 0.02f, 0.8f, 0.05f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 0, 1, 0x18},   // 54
    {3, 0xFF000000, 0.022f, 0.31f, 0.07f, 0.98f, 0.0f, 0.0f, 0, 1, 1, 0, 0, 0x0},   // 55
    {3, 0xFF000088, 0.02f, 0.15f, 0.07f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 56
    {3, 0xFF880000, 0.02f, 0.15f, 0.57f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 57
    {3, 0x88000088, 0.02f, 0.15f, 0.07f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 58
    {3, 0x88880000, 0.02f, 0.15f, 0.57f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},   // 59
    {3, 0xFF000088, 0.02f, 0.18f, 0.1f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 60
    {3, 0x88000088, 0.02f, 0.18f, 0.1f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 61
    {4, 0xFFFFFFFF, 0.02f, 0.04f, 0.05f, -1.0f, 0.001f, 0.001f, 0, 1, 1, 1, 0, 0x98},   // 62
    {4, 0xFFFFFFFF, 0.02f, 0.04f, 0.55f, -1.0f, 0.001f, 0.001f, 0, 1, 1, 1, 0, 0x90},   // 63
    {3, 0xFF000000, 0.02f, 0.16f, 0.05f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 64
    {3, 0xFF000000, 0.022f, 0.8f, 0.93f, 0.98f, 0.0f, 0.0f, 0, 3, 1, 0, 1, 0x0},   // 65
    {2, 0xFF000000, 0.04f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 2, 1, 1, 1, 0x8},   // 66
    {3, 0xFF000000, 0.02f, 0.3f, 0.1f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 67
    {3, 0x88000000, 0.02f, 0.3f, 0.1f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 68
    {3, 0xFF000088, 0.02f, 0.3f, 0.1f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 69
    {3, 0x88000088, 0.02f, 0.3f, 0.1f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x18},   // 70
    {3, 0xFF000000, 0.022f, 0.8f, 0.93f, 0.98f, 0.0f, 0.0f, 0, 3, 1, 0, 1, 0x0},   // 71
    {3, 0xFF000000, 0.022f, 0.8f, 0.93f, 0.95f, 0.0f, 0.0f, 0, 3, 1, 0, 1, 0x0},   // 72
};
// (main_menu.cpp)
const S_TextStyleDesc GAME_INFO_STYLE_DESCS[12] = {
    {4, 0xFFFFFFFF, 0.02f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 1, 0x98},
    {4, 0x00000000, 0.02f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 1, 0x98},
    {2, 0xFF000000, 0.04f, 0.18f, 0.06f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},
    {2, 0xFF000000, 0.04f, 0.05f, 0.65f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},
    {2, 0xFF000000, 0.04f, 0.05f, 0.98f, -1.0f, 0.0f, 0.0f, 0, 3, 1, 1, 0, 0x10},
    {3, 0xFF000000, 0.02f, 0.18f, 0.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},
    {3, 0xFF000000, 0.02f, 0.05f, 0.65f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 0, 0x10},
    {3, 0xFF000000, 0.02f, 0.05f, 0.98f, -1.0f, 0.0f, 0.0f, 0, 3, 1, 1, 0, 0x10},
    {3, 0xFF000000, 0.019f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 1, 0x18},
    {3, 0xFF000000, 0.019f, 0.0f, 0.65f, -1.0f, 0.0f, 0.0f, 0, 1, 1, 1, 1, 0x10},
    {2, 0xFF000000, 0.04f, 0.18f, 0.02f, -1.0f, 0.0f, 0.0f, 0, 1, 2, 1, 0, 0x18},
    {2, 0xFF000000, 0.04f, 0.05f, 0.98f, -1.0f, 0.0f, 0.0f, 0, 3, 2, 1, 0, 0x10},
};
const S_TextStyleDesc CONNECT_STYLE_DESC = {2, 0xFF000000, 0.035f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 3, 0, 1, 0};
// (video_state.cpp)
S_TextStyleDesc Style(int font, float size, float x, bool joins, uint32_t flags)
{
    S_TextStyleDesc desc = {};
    desc.font = font;
    desc.color = 0xFFFFFFFF;
    desc.size = size;
    desc.width = 0.0f;
    desc.x = x;
    desc.y = -1.0f;
    desc.align = 2;
    desc.valign = 1;
    desc.joins = joins ? 1 : 0;
    desc.flags30 = flags;
    return desc;
}
const S_TextStyleDesc CREDITS_STYLE_DESCS[14] = {
    Style(2, 0.06f, -1.0f, false, 0),  Style(3, 0.04f, -1.0f, false, 0),  Style(3, 0.022f, -1.0f, false, 0),
    Style(3, 0.04f, -1.0f, false, 0),  Style(3, 0.025f, -1.0f, false, 0), Style(5, 0.06f, -1.0f, false, 0),
    Style(6, 0.04f, -1.0f, false, 0),  Style(6, 0.022f, -1.0f, false, 0), Style(6, 0.022f, 0.25f, true, 0x18),
    Style(6, 0.022f, 0.5f, true, 0x10), Style(6, 0.022f, 0.75f, true, 0x10), Style(3, 0.022f, 0.25f, true, 0x18),
    Style(3, 0.022f, 0.5f, true, 0x10), Style(3, 0.022f, 0.75f, true, 0x10),
};
