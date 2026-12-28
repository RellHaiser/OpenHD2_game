// Which grips a vehicle's gunner holds (game/seat_grips.h), on frames as they hang in the models.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "game/seat_grips.h"

namespace {

int g_failed;

struct S_Frame {
    const char *name;
    std::vector<S_Frame *> children;

    // As I3D_frame's: the frames below this one, the first by depth.
    S_Frame *FindChildFrame(const char *wanted, uint32_t typeMask)
    {
        for (S_Frame *child : children) {
            if (std::strcmp(child->name, wanted) == 0)
                return child;
            if (S_Frame *found = child->FindChildFrame(wanted, typeMask))
                return found;
        }
        return nullptr;
    }
};

void Check(bool ok, const char *what)
{
    std::printf("%s %s\n", ok ? "ok    " : "FAILED", what);
    g_failed += !ok;
}

} // namespace

int main()
{
    S_Frame left1{"LWS", {}}, right1{"RWS", {}}, left3{"LWS", {}}, right3{"RWS", {}};
    S_Frame left01{"LWS01", {}}, right01{"RWS01", {}};
    const auto find = [](S_Frame &vehicle, S_Frame *seat, int number) { return FindSeatGrips(&vehicle, seat, number, 0xFFFF); };
    {
        S_Frame seat1{"SEAT01", {&left1, &right1}}, seat3{"SEAT03", {&left3, &right3}}, body{"BODY", {&seat1, &seat3}}, car{"car", {&body}};
        const auto a = find(car, &seat1, 1), b = find(car, &seat3, 3);
        Check(a.left == &left1 && a.right == &right1 && !a.numbered, "two guns: the first seat's own");
        Check(b.left == &left3 && b.right == &right3 && !b.numbered, "two guns: the second seat's own");
    }
    {
        // la_JeepsM2, with its frames in either order.
        S_Frame seat1{"SEAT01", {&left01, &right01}}, seat3{"SEAT03", {&left3, &right3}};
        for (const bool turned : {false, true}) {
            S_Frame body{"BODY", {turned ? &seat3 : &seat1, turned ? &seat1 : &seat3}}, car{"car", {&body}};
            const auto a = find(car, &seat1, 1), b = find(car, &seat3, 3);
            Check(a.left == &left01 && a.right == &right01 && a.numbered, "numbered grips: the seat's of that number");
            Check(b.left == &left3 && b.right == &right3 && !b.numbered, "numbered grips: the plain pair stays the other's");
        }
    }
    {
        // la_OpelFAf: the gun and its grips are not below the seat.
        S_Frame seat2{"SEAT02", {}}, gun{"HORT02", {&left1, &right1}}, body{"BODY", {&seat2, &gun}}, car{"car", {&body}};
        const auto a = find(car, &seat2, 2);
        Check(a.left == &left1 && a.right == &right1 && !a.numbered, "grips outside the seat's frame, as in the original");
    }
    {
        S_Frame seat1{"SEAT01", {&left1}}, seat3{"SEAT03", {&left3, &right3}}, body{"BODY", {&seat1, &seat3}}, car{"car", {&body}};
        const auto a = find(car, &seat1, 1);
        Check(a.left == &left1 && a.right == &right3 && !a.numbered, "half a pair at the seat: the vehicle's first ones, as in the original");
    }
    {
        S_Frame gun{"HORT00", {&left1, &right1}}, weapon{"w_mg42Crouch", {&gun}}, bare{"la_jeepuvj", {}};
        const auto a = find(weapon, nullptr, 0), b = find(bare, nullptr, 0);
        Check(a.left == &left1 && a.right == &right1 && !a.numbered, "a stationary weapon");
        Check(!b.left && !b.right && !b.numbered, "no grips");
    }
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
