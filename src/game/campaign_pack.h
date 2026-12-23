// Custom campaigns from folders of their own (not the original's): Campaigns\<folder>\campaign.xml, one campaign or
// one collection of missions each. docs/Custom_Campaigns.md describes the file. Read once; C_Campaign::LoadFiles
// makes the campaign trees of them, after the .gdt files'.
#pragma once

#include <memory>
#include <vector>

#include "common/c_str.h"
#include "game/campaign.h"
#include "game/game_texts.h"

// The text ids are g_texts': the packs' texts are added to it, from FIRST_PACK_TEXT on.
struct S_PackObjective {
    int text = -1;
    bool bonus = false;
};

struct S_PackMission {
    C_str directory;                                    // missions\<directory>
    C_str image;                                        // the menus' picture
    C_str briefing;                                     // a video before the equipment (empty: none)
    C_str movie;                                        // a video before the mission (empty: none)
    int name = -1;                                      // the menus' lines
    int title = -1;                                     // the title, then the place and date, the description, ...
    int loading = -1;                                   // the loading screen's text
    bool changeSquad = false;                           // the squad's screen before it (dead soldiers replaced)
    // The equipment screen's kind (0: none) and items.
    int equipment = 0;
    std::vector<S_CampaignItem> items;
    std::vector<S_PackObjective> objectives;
};

struct S_PackOperation {
    int name = -1;
    C_str intro;                                        // a video before it (empty: none)
    std::vector<S_PackMission> missions;
};

struct S_CampaignPack {
    C_str key;                                          // its id, in small letters
    C_str folder;                                       // Campaigns\<folder>
    int name = -1;
    int description = -1;                               // (-1: none)
    C_str image;
    C_str outro;                                        // a video after its last operation (empty: none)
    bool standalone = false;                            // missions on their own, each its own operation
    unsigned modes = 0;                                 // 1 << PLAY_MODE_*
    std::vector<S_PackOperation> operations;
    // The texts the missions' scripts name by numbers (g_texts' while the campaign is the one played).
    C_GameTexts texts;
};

constexpr int FIRST_PACK_TEXT = 0x10000000;

// The packs, by their folders' names; read at the first call. What was read and what was wrong with the others is
// written to Campaigns\campaigns.log.
const std::vector<std::unique_ptr<S_CampaignPack>> &GetCampaignPacks();
