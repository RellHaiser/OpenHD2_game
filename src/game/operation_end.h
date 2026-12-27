// The operation's end (vtable 0x00815c90, 0x1B0 bytes; the campaign screen kind 6): the history of
// the operation just finished on its own model ("CAMPAIGN COMPLETED"), until Space or Escape. Part
// 9g-i.
#pragma once

#include <cstdint>
#include <string>

#include "game/menu_state.h"

class I3D_frame;
struct S_ScreenDesc;

// An operation's end screen. (The original has a table at 0x00841670, ten rows per campaign, with a colour and a title that
// are the same in all.)
struct S_OperationEnd {
    std::string model;                                  // the screen's model ("f_s_arctic", ..)
    uint32_t historyText;
};

class C_OperationEndMenu : public C_MenuState {   // destructor and deleting destructor: 0x006c2190 (DS 0x00707df0), 0x006c2170 (DS 0x00707dc0)
public:
    // (Inline in C_GameApp::StartStep; the destructor is the base's: 0x006c2170.)
    C_OperationEndMenu() = default;

    int GetTypeId() const override { return GAME_STATE_TYPE_OPERATION_END_MENU; }   // 0x1C 0x006c2160

    void OnMessage(S_ControlMessage *) override {}      // 0x34 0x0068c060
    // The screen (the operation's model: none in the table, its model not loaded: false), its texts,
    // opened. True.
    bool BuildScreens() override;                       // 0x38 0x0068c0d0
    void OnStop() override {}                           // 0x3C 0x0068c050
    bool OnStart(void *) override { return true; }      // 0x40 0x0068c040 (DS 0x006c9a00)
    // Escape or Space: the screen cleared, flipped, the state ended (the campaign's next step). True.
    bool OnInput(float *held, float *pressed) override; // 0x44 0x0068c070 (DS 0x006c9a60)

    // The operation played's (campaigns.toml; Czechoslovakia has none), the first campaign's first one's for an operation that
    // the original's table has no place for (game_tables::OperationEnd).
    // (Port) A custom campaign's: that screen, a folder's text, else the operation's name.
    static S_OperationEnd GetOperationEnd();            // 0x0068c000

private:
    // The title (its style, the text, the colour), the bar's "Press space to continue ...", the
    // history (the colour) where the model has their frames. True.
    bool DescribeScreen(S_ScreenDesc *desc, I3D_frame *model);   // 0x0068c3e0
    // (Port) A folder's campaign's picture of the operation over the screen's photo.
    void AddPicture(I3D_frame *model);
};
