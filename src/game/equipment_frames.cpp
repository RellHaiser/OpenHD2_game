#include "common/crt.h"
#include "game/equipment_frames.h"

#include <cstring>
#include <string>

#include "game/data_tables.h"
#include "game/human_equipment.h"
#include "ls3d/i3d.h"

namespace equipment {

// (The initializers' bits: 0x3e33ce64 0x3e38e150 0xbe0883ba, 0x3c891700 0x3e0da986 0xbc8f6d91,
// 0xba79e432 0x3e20edc4 0xbe07878b. Fixed in part 9e-i: the port's first values were a little off.)
const S_vector g_longGunModelOffset(0.175592005f, 0.180546999f, -0.133314997f);   // 0x0098ada0
const S_vector g_headModelOffset(0.0167346001f, 0.138341993f, -0.0175083f);   // 0x0098ad90
const S_vector g_backpackModelOffset(-0.000953259994f, 0.157157004f, -0.132352993f);   // 0x0098ad80

const char *const HAND_DUMMY1 = "HW1";
const char *const JOINT_C = "c";
const char *const JOINT_D = "d";
const char *const JOINT_F = "f";
const char *const JOINT_O = "o";
const char *const JOINT_U = "u";
const char *const JOINT_Q = "q";
const char *const BACKLINK_DUMMY = "backlink";
const char *const MAGAZINE_FRAME = "mag1";

// Matrix of `axis` rotated by `angle`.
S_matrix Rotation(const S_vector &axis, float angle)
{
    S_quat rot;
    rot.Make(axis, angle);
    return rot.RotationMatrix();
}

// Turns a frame by `angle` about `axis` in its own space (the local matrix times the
// rotation; the scale is kept).
void Rotate(I3D_frame *frame, const S_vector &axis, float angle)
{
    const S_matrix local = frame->GetLocalMatrix();
    frame->SetLocalMatrix(local * Rotation(axis, angle));
}

// Turns a frame about the cross product of its y and x axes (its local -z).
void RotateAboutYxX(I3D_frame *frame, float angle)
{
    const S_matrix local = frame->GetLocalMatrix();
    frame->SetLocalMatrix(local * Rotation(local(1).Cross(local(0)), angle));
}

// Position that brings a model's "backlink" dummy to its parent joint: minus the dummy's
// position, through the local matrix of the dummy's parent.
S_vector BacklinkOffset(I3D_frame *backlink)
{
    I3D_frame *parent = backlink->GetParent();
    return -backlink->GetPos() * parent->GetLocalMatrix();
}

static std::vector<S_HolsterModel> g_holsterModels;
static bool g_holsterModelsRead;

void ReadHolsters()
{
    std::vector<std::string> problems;
    g_holsterModels = ReadHolsterModels(data_tables::Read("holsters", CheckHolsterLayer, problems), problems);
    data_tables::Report(problems);
    g_holsterModelsRead = true;
}

const S_HolsterModel *FindHolsterModel(const char *model)
{
    if (!g_holsterModelsRead)
        ReadHolsters();
    for (const S_HolsterModel &known : g_holsterModels) {
        if (_stricmp(known.model.c_str(), model) == 0)
            return &known;
    }
    return nullptr;
}

std::vector<I3D_frame *> FindHolsterJoints(I3D_model *body, const S_HolsterModel &model)
{
    std::vector<I3D_frame *> joints;
    for (const S_HolsterFrame &frame : model.frames) {
        I3D_frame *joint = body->FindChildFrame(frame.joint.c_str(), FRAME_MASK_ANY);
        joints.push_back(joint ? joint : body->FindChildFrame(JOINT_C, FRAME_MASK_ANY));
    }
    return joints;
}

} // namespace equipment
