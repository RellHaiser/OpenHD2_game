// (Port) Double precision for the arithmetic of a scope. In 32-bit Windows builds the main loop leaves the x87 at single
// precision (RunGame in app.cpp, as Direct3D does), which cuts doubles too: a file's numbers would depend on whether they are read
// before the loop, as a dedicated server's tables, or in it, as a joining client's. Other builds have no such setting.
#pragma once

#if defined(_MSC_VER) && defined(_M_IX86)
#include <cfloat>
#endif

class C_DoublePrecision {
public:
    C_DoublePrecision(const C_DoublePrecision &) = delete;
    C_DoublePrecision &operator=(const C_DoublePrecision &) = delete;
#if defined(_MSC_VER) && defined(_M_IX86)
    C_DoublePrecision()
    {
        _controlfp_s(&m_before, 0, 0);
        Set(_PC_53);
    }
    ~C_DoublePrecision() { Set(m_before); }

private:
    static void Set(unsigned int precision)
    {
        unsigned int now;
        _controlfp_s(&now, precision, _MCW_PC);
    }
    unsigned int m_before = 0;
#else
    C_DoublePrecision() {}
    ~C_DoublePrecision() {}
#endif
};
