// What the strips and belts of mounted guns share (see belt_parts.h).
#include "game/belt_parts.h"

#include <cstdio>
#include <cstring>
#include <string>

#include "game/belt_feed.h"                             // FrameProperty
#include "ls3d/i3d.h"

namespace {

uint32_t __stdcall CollectFixed(I3D_frame *frame, void *context)
{
    if (std::strstr(frame->GetUserProps(), "fixedbelt"))
        static_cast<std::vector<I3D_frame *> *>(context)->push_back(frame);
    return 0;
}

} // namespace

I3D_frame *belt_parts::AddCopy(I3D_frame *source, I3D_frame *parent)
{
    I3D_frame *copy = I3DGetDriver()->CreateVisual(source->GetVisualType());
    if (!copy)
        return nullptr;
    copy->Duplicate(source);
    copy->SetName("beltpart");                          // (none of the names that the game looks for)
    static_cast<I3D_visual *>(copy)->VisualFlags() |= VISFLAGS_1000;
    copy->LinkTo(parent, 0);
    copy->SetPosInline(S_vector(0.0f, 0.0f, 0.0f));
    copy->SetOn(false);
    copy->Update();
    return copy;
}

bool belt_parts::IsOf(const I3D_frame *frame, int seat, int barrel)
{
    char name[16];
    std::snprintf(name, sizeof name, "%02d_%02d", seat, barrel);
    const std::string of = FrameProperty(frame->GetUserProps(), "of");
    return of.empty() || of == name;
}

void belt_parts::Remove(I3D_frame *frame)
{
    if (!frame)
        return;
    frame->LinkTo(nullptr, 0);
    frame->Release();
}

void C_FixedBelt::Hide(I3D_frame *model, int seat, int barrel)
{
    Restore();
    std::vector<I3D_frame *> found;
    model->EnumFrames(&CollectFixed, &found, FRAME_MASK_VISUAL, nullptr);
    for (I3D_frame *frame : found) {
        if (!belt_parts::IsOf(frame, seat, barrel))
            continue;
        m_frames.push_back(frame);
        frame->AddRef();
        frame->SetOn(false);
    }
}

void C_FixedBelt::Restore()
{
    for (I3D_frame *frame : m_frames) {
        frame->SetOn(true);
        frame->Release();
    }
    m_frames.clear();
}
