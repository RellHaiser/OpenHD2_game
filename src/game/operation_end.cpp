// The operation's end screen (game/operation_end.h, part 9g-i).
#include "game/operation_end.h"

#include <cstring>
#include <iterator>

#include "game/campaign.h"
#include "game/campaign_pack.h"
#include "game/controls.h"
#include "game/pending.h"
#include "game/profile.h"
#include "game/screen.h"
#include "ls3d/i3d.h"
#include "ls3d/igraph.h"

namespace {

// The texts: "CAMPAIGN COMPLETED", the operations' histories (17750 ..), "Press space to continue ...".
constexpr uint32_t TEXT_COMPLETED = 0x45BA, TEXT_PRESS_SPACE = 0x7F8;
constexpr uint32_t COLOUR = 0xFF000000;
constexpr uint32_t TITLE_STYLE = 0xA, BIG_TITLE_STYLE = 0x59, BAR_STYLE = 0xD, HISTORY_STYLE = 3;
constexpr int CONTROL_LABEL = 0x12, CONTROL_TEXT = 0x13;
// The keys (DirectInput's codes).
constexpr int KEY_ESCAPE = 1, KEY_SPACE = 0x39;
constexpr int ROWS_PER_CAMPAIGN = 10, OPERATIONS = 8;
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

// 0x00841670 (the unused rows zero).
static const S_OperationEnd g_operationEnds[2 * ROWS_PER_CAMPAIGN] = {
    {"f_s_tutorial", COLOUR, true, TEXT_COMPLETED, 17760, -1},
    {"f_s_arctic", COLOUR, true, TEXT_COMPLETED, 17750, -1},
    {"f_s_africa", COLOUR, true, TEXT_COMPLETED, 17751, -1},
    {"f_s_norway", COLOUR, true, TEXT_COMPLETED, 17752, -1},
    {"f_s_burma", COLOUR, true, TEXT_COMPLETED, 17753, -1},
    {"f_s_alps", COLOUR, true, TEXT_COMPLETED, 17754, -1},
    {"f_s_norman", COLOUR, true, TEXT_COMPLETED, 17755, -1},
    {"", COLOUR, true, 0xFFFFFFFF, 0xFFFFFFFF, -1},
    {},
    {},
    {"f_s_LaRochel", COLOUR, true, TEXT_COMPLETED, 17756, -1},
    {"f_s_libye", COLOUR, true, TEXT_COMPLETED, 17757, -1},
    {"f_s_sicily", COLOUR, true, TEXT_COMPLETED, 17758, -1},
    {"f_s_burgundy", COLOUR, true, TEXT_COMPLETED, 17759, -1},
};

const S_OperationEnd *C_OperationEndMenu::GetOperationEnd()
{
    C_Campaign *campaign = g_gameProfile.m_campaign;
    const int current = campaign->GetCurrentIndex();
    if (current == 0 || current == 1) {
        const int operation = campaign->GetOperationIndex(current);
        if (operation >= 0 && operation < OPERATIONS)
            return &g_operationEnds[operation + current * ROWS_PER_CAMPAIGN];
    }
    // (Port) Not the tutorial's history: the campaign's own.
    if (!campaign->GetKey(current).IsEmpty()) {
        static S_OperationEnd custom;
        custom = g_operationEnds[0];
        const S_PackOperation *operation = PackOperation();
        custom.historyText = static_cast<uint32_t>(operation && operation->endText >= 0
                                                       ? operation->endText
                                                       : campaign->GetOperationId(current, campaign->GetOperationIndex(current)));
        return &custom;
    }
    return &g_operationEnds[0];
}

bool C_OperationEndMenu::BuildScreens()
{
    const char *file = GetModelFile();
    if (!file)
        return false;
    S_MenuDesc menu;
    menu.AddScreen("Campaign_debrief", file);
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
        const S_OperationEnd *end = GetOperationEnd();
        AddDescMessage(title, 0, CONTROL_MSG_SET_TEXT_ID, end->bigTitle ? BIG_TITLE_STYLE : TITLE_STYLE,
                       end->titleText);
        AddDescMessage(title, 0, CONTROL_MSG_SET_COLOUR, GetOperationEnd()->colour);
    }
    if (model->FindChildFrame("textbar", FRAME_MASK_VISUAL))
        AddDescMessage(desc->AddControl(CONTROL_TEXT, "textbar"), 0, CONTROL_MSG_SET_TEXT_ID, BAR_STYLE,
                       TEXT_PRESS_SPACE);
    if (model->FindChildFrame("text01", FRAME_MASK_VISUAL)) {
        S_ControlDesc *history = desc->AddControl(CONTROL_LABEL, "text01");
        AddDescMessage(history, 0, CONTROL_MSG_SET_TEXT_ID, HISTORY_STYLE, GetOperationEnd()->historyText);
        AddDescMessage(history, 0, CONTROL_MSG_SET_COLOUR, GetOperationEnd()->colour);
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
