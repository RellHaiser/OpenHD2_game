// The frames and the helpers the human's equipment models (game/human_equipment.cpp) and the
// menus' soldier (game/menu_soldier.cpp, part 9e-i, its own copies of the offsets and the code)
// share: the models' offsets from their joints, the joints' and the item models' frame names,
// the holsters (holster_table.h) and the joints they hang on, the rotations of the long guns.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "game/holster_table.h"
#include "ls3d/math.h"

class I3D_frame;
class I3D_model;

namespace equipment {

// Offsets of the models from their joints (set by the static initializers 0x0078cd60,
// 0x0078cd90 and 0x0078cdc0; the soldier's copies by 0x007d0230, 0x007d0260 and 0x007d0290).
extern const S_vector g_longGunModelOffset;             // 0x0098ada0 (the soldier's 0x0098afc0)
extern const S_vector g_headModelOffset;                // 0x0098ad90 (0x0098afb0)
extern const S_vector g_backpackModelOffset;            // 0x0098ad80 (0x0098afa0)

// Frames of the human model.
extern const char *const HAND_DUMMY1;                   // "HW1"
extern const char *const JOINT_C;                       // "c": most holster frames
extern const char *const JOINT_D;                       // "d": the back
extern const char *const JOINT_F;                       // "f": the head
extern const char *const JOINT_O;                       // "o"
extern const char *const JOINT_U;                       // "u"
extern const char *const JOINT_Q;                       // "q"
// Frames of the item models.
extern const char *const BACKLINK_DUMMY;                // "backlink": where a long gun hangs on the back
extern const char *const MAGAZINE_FRAME;                // "mag1"

// Matrix of `axis` rotated by `angle`.
S_matrix Rotation(const S_vector &axis, float angle);
// Turns a frame by `angle` about `axis` in its own space (the local matrix times the rotation;
// the scale is kept).
void Rotate(I3D_frame *frame, const S_vector &axis, float angle);
// Turns a frame about the cross product of its y and x axes (its local -z).
void RotateAboutYxX(I3D_frame *frame, float angle);
// Position that brings a model's "backlink" dummy to its parent joint: minus the dummy's
// position, through the local matrix of the dummy's parent.
S_vector BacklinkOffset(I3D_frame *backlink);
// The holsters of a model of a soldier (its file name without path and extension); null: not in holsters.toml. (The
// original's tables: the sets 0x0084f7e8, the models 0x0084f810, the frames 0x0084fbd8.)
const S_HolsterModel *FindHolsterModel(const char *model);
// holsters.toml read: when a model is first asked for, and again by table_reload.h.
void ReadHolsters();
// The joint of `body` for each of the model's frames. (Before the holster set, which may have such names too, is linked.)
std::vector<I3D_frame *> FindHolsterJoints(I3D_model *body, const S_HolsterModel &model);

} // namespace equipment
