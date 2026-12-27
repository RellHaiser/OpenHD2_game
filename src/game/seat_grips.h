// The grips of a gunner's weapon: the dummies "LWS" and "RWS", which his hands hold.
//
// The original takes the first pair in the whole vehicle, so with two guns both gunners would hold the same one. (Port) A
// seat's own pair goes first:
//   1. "LWS" and "RWS" below the seat's frame;
//   2. "LWS<nn>" and "RWS<nn>" anywhere in the vehicle, nn the seat's number as in "SEAT<nn>". The original does not see these,
//      so a model with one plain pair and numbered ones for its other guns works in it too (S_SeatGrips::numbered);
//   3. the first pair in the vehicle, as in the original. The game's own vehicles have one pair at most, some of them outside
//      the seat's frame (la_OpelFAf).
#pragma once

#include <cstdint>
#include <cstdio>

template <class T_Frame> struct S_SeatGrips {
    T_Frame *left = nullptr;                            // (3 can find one without the other, as the original)
    T_Frame *right = nullptr;
    bool numbered = false;                              // found by the seat's number
};

// `seatFrame`: the seat's "SEAT<nn>" dummy (null: none, a stationary weapon's); `typeMask`: FindChildFrame's.
template <class T_Frame> S_SeatGrips<T_Frame> FindSeatGrips(T_Frame *vehicle, T_Frame *seatFrame, int seat, uint32_t typeMask)
{
    S_SeatGrips<T_Frame> grips;
    if (seatFrame) {
        grips.left = seatFrame->FindChildFrame("LWS", typeMask);
        grips.right = seatFrame->FindChildFrame("RWS", typeMask);
        if (grips.left && grips.right)
            return grips;
        char left[16];
        char right[16];
        std::snprintf(left, sizeof left, "LWS%02d", seat);
        std::snprintf(right, sizeof right, "RWS%02d", seat);
        grips.left = vehicle->FindChildFrame(left, typeMask);
        grips.right = vehicle->FindChildFrame(right, typeMask);
        grips.numbered = grips.left && grips.right;
        if (grips.numbered)
            return grips;
    }
    grips.left = vehicle->FindChildFrame("LWS", typeMask);
    grips.right = vehicle->FindChildFrame("RWS", typeMask);
    return grips;
}
