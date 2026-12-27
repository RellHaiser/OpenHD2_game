// The operation's end screen (game/operation_end.h, part 9g-i).
#include "game/operation_end.h"

#include <cstring>
#include <iterator>

#include "game/campaign.h"
#include "game/campaign_pack.h"
#include "game/controls.h"
#include "game/game_tables.h"
#include "game/pending.h"
#include "game/profile.h"
#include "game/screen.h"
#include "ls3d/i3d.h"
#include "ls3d/igraph.h"

namespace {

// The texts: "CAMPAIGN COMPLETED", the operations' histories (17750 ..), "Press space to continue ...".
constexpr uint32_t TEXT_COMPLETED = 0x45BA, TEXT_PRESS_SPACE = 0x7F8;
constexpr uint32_t NO_TEXT = 0xFFFFFFFF;
constexpr uint32_t COLOUR = 0xFF000000;
constexpr uint32_t TITLE_STYLE = 0x59, BAR_STYLE = 0xD, HISTORY_STYLE = 3;
constexpr int CONTROL_LABEL = 0x12, CONTROL_TEXT = 0x13;
// The keys (DirectInput's codes).
constexpr int KEY_ESCAPE = 1, KEY_SPACE = 0x39;
#ifndef HD2_DEDICATED   // no pictures on the server
// The photo on the first row's screen (the same on all; the screen is 1 wide, 0.75 high) and the depth over it, under the
// texts' -0.002; the menus' pictures' texture mode (controls.cpp's).
constexpr float PHOTO_LEFT = 80.0f / 1024, PHOTO_RIGHT = 483.0f / 1024, PHOTO_TOP = -116.0f / 1024,
                PHOTO_BOTTOM = -393.0f / 1024, PHOTO_DEPTH = -0.001f;
constexpr uint32_t PICTURE_TEXTURE_MODE = 0x400;
#endif

// The operation played of a folder's campaign (null: another's).
const S_PackOperation *PackOperation()
{
    C_Campaign *campaign = g_gameProfile.m_campaign;
    const S_CampaignPack *pack = campaign->GetPack(campaign->GetCurrentIndex());
    const int operation = campaign->GetOperationIndex(campaign->GetCurrentIndex());
    return pack && operation >= 0 && static_cast<size_t>(operation) < pack->operations.size()
               ? &pack->operations[static_cast<size_t>(operation)]
               : nullptr;
}

}   // namespace

S_OperationEnd C_OperationEndMenu::GetOperationEnd()
{
    C_Campaign *campaign = g_gameProfile.m_campaign;
    const int current = campaign->GetCurrentIndex();
    const bool isCustom = !campaign->GetKey(current).IsEmpty();
    const game_tables::S_CampaignOperation &rules =
        game_tables::OperationEnd(isCustom ? -1 : current, campaign->GetOperationIndex(current));
    S_OperationEnd end = {rules.endModel, static_cast<uint32_t>(rules.endText)};
    // (Port) Not the tutorial's history: the campaign's own.
    if (isCustom) {
        const S_PackOperation *operation = PackOperation();
        end.historyText = static_cast<uint32_t>(operation && operation->endText >= 0
                                                    ? operation->endText
                                                    : campaign->GetOperationId(current, campaign->GetOperationIndex(current)));
    }
    return end;
}

bool C_OperationEndMenu::BuildScreens()
{
    const std::string file = GetOperationEnd().model;   // (0x0068c0c0)
    if (file.empty())
        return false;
    S_MenuDesc menu;
    menu.AddScreen("Campaign_debrief", file.c_str());
    for (S_ScreenDesc *desc : menu.screens) {
        I3D_frame *model = LoadModel(desc->name.c_str(), desc->file.c_str());
        if (!model)
            return false;
        if ((desc->id & 0xFC000000) == 1u << SCREEN_ID_SHIFT)
            DescribeScreen(desc, model);
        AddPicture(model);
        auto *screen = new C_Screen(m_scene, model);
        screen->Build(desc);
        screen->HandleMessages(desc->messages);
        m_screens.push_back(screen);
    }
    S_ControlMessage open;
    open.id = MENU_MSG_OPEN_SCREEN;
    open.value = 1;
    HandleMessage(&open);
    return true;
}

bool C_OperationEndMenu::DescribeScreen(S_ScreenDesc *desc, I3D_frame *model)
{
    if (model->FindChildFrame("title", FRAME_MASK_VISUAL)) {
        S_ControlDesc *title = desc->AddControl(CONTROL_TEXT, "title");
        AddDescMessage(title, 0, CONTROL_MSG_SET_TEXT_ID, TITLE_STYLE, TEXT_COMPLETED);
        AddDescMessage(title, 0, CONTROL_MSG_SET_COLOUR, COLOUR);
    }
    if (model->FindChildFrame("textbar", FRAME_MASK_VISUAL))
        AddDescMessage(desc->AddControl(CONTROL_TEXT, "textbar"), 0, CONTROL_MSG_SET_TEXT_ID, BAR_STYLE,
                       TEXT_PRESS_SPACE);
    const uint32_t historyText = GetOperationEnd().historyText;
    if (historyText != NO_TEXT && model->FindChildFrame("text01", FRAME_MASK_VISUAL)) {
        S_ControlDesc *history = desc->AddControl(CONTROL_LABEL, "text01");
        AddDescMessage(history, 0, CONTROL_MSG_SET_TEXT_ID, HISTORY_STYLE, historyText);
        AddDescMessage(history, 0, CONTROL_MSG_SET_COLOUR, COLOUR);
    }
    return true;
}

void C_OperationEndMenu::AddPicture(I3D_frame *model)
{
#ifndef HD2_DEDICATED   // no textures in LS3DRF.dll
    const S_PackOperation *operation = PackOperation();
    auto *screen = static_cast<I3D_object_visual *>(model->FindChildFrame("screen", FRAME_MASK_VISUAL));
    IImage *image = nullptr;
    if (!operation || operation->endImage.IsEmpty() || !screen ||
        GetIGraph()->LoadTexture(operation->endImage.c_str(), nullptr, PICTURE_TEXTURE_MODE, &image) < 0)
        return;
    struct S_Vertex {
        S_vector pos, normal;
        float u, v;
    };
    static_assert(sizeof(S_Vertex) == 0x20, "a mesh level's");
    const S_vector towards(0.0f, 0.0f, -1.0f);
    const S_Vertex corners[4] = {{S_vector(PHOTO_LEFT, PHOTO_TOP, PHOTO_DEPTH), towards, 0.0f, 0.0f},
                                 {S_vector(PHOTO_RIGHT, PHOTO_TOP, PHOTO_DEPTH), towards, 1.0f, 0.0f},
                                 {S_vector(PHOTO_RIGHT, PHOTO_BOTTOM, PHOTO_DEPTH), towards, 1.0f, 1.0f},
                                 {S_vector(PHOTO_LEFT, PHOTO_BOTTOM, PHOTO_DEPTH), towards, 0.0f, 1.0f}};
    const uint16_t indices[] = {0, 1, 2, 0, 2, 3, 2, 1, 0, 3, 2, 0};   // (both sides)
    I3D_driver *driver = I3DGetDriver();
    I3D_material *material = driver->CreateMaterial();
    material->CopyFrom(screen->GetVisualMesh()->GetLevel(0)->GetFaceGroup(0)->material);
    material->SetTexture(reinterpret_cast<I3D_texture *>(image));
    image->Release();
    I3D_mesh_level *level = driver->CreateMeshLevel();
    std::memcpy(level->AllocVertices(4), corners, sizeof corners);
    level->UnlockVertices();
    I3D_face_group *group = driver->CreateFaceGroup();
    group->SetMaterial(material);
    material->Release();
    std::memcpy(group->AllocFaces(static_cast<int>(std::size(indices)) / 3), indices, sizeof indices);
    group->Unlock();
    level->AddFaceGroup(group);
    level->Unknown2C();
    I3D_mesh *mesh = driver->CreateMesh();
    mesh->SetLevel(level, 0);
    level->Release();
    auto *picture = static_cast<I3D_object_visual *>(driver->CreateVisual(I3DVISUAL_OBJECT));
    picture->SetMesh(mesh, 0);
    mesh->Release();
    picture->LinkTo(model, 0);
    picture->SetName("picture");
    picture->RefreshLevels();
    picture->SetOn(true);
    picture->Update();
    m_models.push_back(picture);
#else
    (void)model;
#endif
}

bool C_OperationEndMenu::OnInput(float *, float *)
{
#ifndef HD2_DEDICATED   // no keyboard on the server: the server's copy only returns true
    const int key = GetIGraph()->GetAsciiKey();
    if (key == KEY_ESCAPE || key == KEY_SPACE) {
        GetIGraph()->Clear(0, 1.0f, 3);
        GetIGraph()->Flip();
        m_state = GAME_STATE_ENDED;
    }
#endif
    return true;
}
