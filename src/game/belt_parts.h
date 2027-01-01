// (Port) What the strips and belts of mounted guns (weapon_strip.h, weapon_belt.h) share: the copies of their models' parts,
// and the fixed strip or belt in the gun's model that they stand in for.
#pragma once

#include <vector>

class I3D_frame;

namespace belt_parts {

// A copy of the visual `source` on `parent`, off. It does not count for the gun's collision box (C_StaticWeapon::UpdateVolume).
// Null: it could not be made.
I3D_frame *AddCopy(I3D_frame *source, I3D_frame *parent);
// Whether the frame is for this barrel: the "of=NN_NN" in its properties is, or there is none.
bool IsOf(const I3D_frame *frame, int seat, int barrel);
// Takes a frame made for a strip or belt off the model. (May be null.)
void Remove(I3D_frame *frame);

} // namespace belt_parts

// The visuals with "fixedbelt" in their properties: what the original game draws. Hidden while this holds them. On a model with several
// guns "of=<seat>_<barrel>" beside it says whose it is.
class C_FixedBelt {
public:
    C_FixedBelt() = default;
    ~C_FixedBelt() { Restore(); }
    C_FixedBelt(const C_FixedBelt &) = delete;
    C_FixedBelt &operator=(const C_FixedBelt &) = delete;

    void Hide(I3D_frame *model, int seat, int barrel);
    void Restore();

private:
    std::vector<I3D_frame *> m_frames;
};
