// The controllers' messages when a stream ends too soon: game/controller_messages.cpp linked as it is, with
// net/bitstream.cpp. The readers (C_PlayerController::OnMessage2 and the others) read messages until CTRL_MSG_END. Past
// the end of a stream every bit is 0, which is a message too: a player's datagram cut short once kept a server in that
// loop for ever. Each message is cut here at every length, and reading it must end. The humans and the game are faked.
// MinGW; build.bat; runs controller_messages_test.exe ("controller_messages: N checks, 0 failures").
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#endif

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

#include "game/actors_module.h"
#include "game/controller_messages.h"
#include "game/game.h"
#include "game/human.h"
#include "game/item_defs.h"
#include "game/pending.h"
#include "net/bitstream.h"

uint32_t g_gameRole = GAME_ROLE_CLIENT;
S_NetPlayer *g_netPlayerTable;
int g_netPlayerCount;

namespace {

int checks, failures;
#define CHECK(cond)                                                                 \
    do {                                                                            \
        ++checks;                                                                   \
        if (!(cond)) {                                                              \
            ++failures;                                                             \
            std::printf("FAIL %s:%d: %s\n", __func__, __LINE__, #cond);             \
        }                                                                           \
    } while (0)

// More steps than any stream here has messages or items: a loop that does not end.
constexpr int ENDLESS = 10000;
int g_itemsAsked;

[[noreturn]] void Finish()
{
    std::printf("controller_messages: %d checks, %d failures\n", checks, failures);
    std::fflush(stdout);
    std::exit(failures != 0);
}

alignas(16) unsigned char g_human[0x10000];
alignas(16) unsigned char g_fakeGame[0x10000];
int g_printed;

}  // namespace

// ---- the game, faked

C_Item *C_Human::FindItemByUid(int) const
{
    if (++g_itemsAsked > ENDLESS) {
        CHECK(!"the inventory check's items never end");
        Finish();
    }
    return nullptr;
}
const char *C_Human::GetFullName() const { return "somebody"; }
int C_Human::GetControllerType() const { return 0; }
void C_Human::GetEquipmentState(S_SoldierState &) const {}
void C_Human::CreateEquipment(S_SoldierState *) {}
C_Actor *C_ActorsModule::GetActorById(int) const { return nullptr; }
C_game *GetGame() { return reinterpret_cast<C_game *>(g_fakeGame); }
void C_game::Print(const char *, ...) { ++g_printed; }
C_ItemDef *GetItemDef(int) { return nullptr; }
void NetWriteSoldierState(C_NetMessage *, S_SoldierState &, bool) {}
void NetReadSoldierState(C_NetMessage *, S_SoldierState &, bool) {}

namespace {

std::unique_ptr<S_ControllerMessage> MakeMessage(int type)
{
    switch (type) {
    case CTRL_MSG_CONTROLS: return std::make_unique<S_MsgControls>();
    case CTRL_MSG_HIT: return std::make_unique<S_MsgHit>();
    case CTRL_MSG_PUT_ON_UNIFORM: return std::make_unique<S_MsgPutOnUniform>();
    case CTRL_MSG_COMMAND: return std::make_unique<S_MsgCommand>();
    case CTRL_MSG_CONTROL_STATE: return std::make_unique<S_MsgControlState>();
    case CTRL_MSG_USE_OBJECT: return std::make_unique<S_MsgUseObject>();
    case CTRL_MSG_MOVE_ITEM: return std::make_unique<S_MsgMoveItem>();
    case CTRL_MSG_TRANSFER_ITEM: return std::make_unique<S_MsgTransferItem>();
    case CTRL_MSG_PICK_UP_ITEM: return std::make_unique<S_MsgPickUpItem>();
    case CTRL_MSG_DROP_ITEM: return std::make_unique<S_MsgDropItem>();
    case CTRL_MSG_TAKE_FROM_BOX: return std::make_unique<S_MsgTakeFromBox>();
    case CTRL_MSG_ACTION: return std::make_unique<S_MsgAction>();
    case CTRL_MSG_INVENTORY_CHECK: {
        auto message = std::make_unique<S_MsgInventoryCheck>();
        message->human = reinterpret_cast<C_Human *>(g_human);
        return message;
    }
    case CTRL_MSG_HEAL: return std::make_unique<S_MsgHeal>();
    case CTRL_MSG_REMOTE_REQUEST: return std::make_unique<S_MsgRemoteRequest>();
    case CTRL_MSG_SOLDIER_CLASS: return std::make_unique<S_MsgSoldierClass>();
    case CTRL_MSG_17: return std::make_unique<S_Msg17>();
    case CTRL_MSG_ANIMATION: return std::make_unique<S_MsgAnimation>();
    case CTRL_MSG_SAY: return std::make_unique<S_MsgSay>();
    case CTRL_MSG_21: return std::make_unique<S_Msg21>();
    case CTRL_MSG_SUSPEND: return std::make_unique<S_MsgSuspend>();
    case CTRL_MSG_23: return std::make_unique<S_Msg23>();
    default: return nullptr;                            // not read, as the readers' default
    }
}

// Reads as the controllers do: how many messages before the end, or -1 if there is none.
int ReadAll(C_NetMessage &msg)
{
    for (int count = 0; count < ENDLESS; ++count) {
        const int type = ReadControllerMessageType(msg);
        if (type == CTRL_MSG_END)
            return count;
        if (const auto message = MakeMessage(type))
            message->Read(msg);
    }
    return -1;
}

void TestType()
{
    uint32_t words[4] = {};
    C_BitStream writer(words, sizeof words * 8);
    writer.WriteBits(CTRL_MSG_USE_OBJECT, CTRL_MSG_TYPE_BITS);
    writer.WriteBits(CTRL_MSG_CONTROLS, CTRL_MSG_TYPE_BITS);
    writer.WriteBits(CTRL_MSG_DISGUISE + 6, CTRL_MSG_TYPE_BITS);
    writer.WriteBits(CTRL_MSG_END, CTRL_MSG_TYPE_BITS);
    // Whole: as written, the last type up to the stream's very end.
    C_NetMessage msg;
    msg.Attach(words, 4 * CTRL_MSG_TYPE_BITS);
    CHECK(ReadControllerMessageType(msg) == CTRL_MSG_USE_OBJECT);
    CHECK(ReadControllerMessageType(msg) == CTRL_MSG_CONTROLS);
    CHECK(ReadControllerMessageType(msg) == CTRL_MSG_DISGUISE + 6);
    CHECK(ReadControllerMessageType(msg) == CTRL_MSG_END && msg.IsValid());
    // Past the end: the end, each time.
    CHECK(ReadControllerMessageType(msg) == CTRL_MSG_END && !msg.IsValid());
    CHECK(ReadControllerMessageType(msg) == CTRL_MSG_END);
    // A type cut short, and an empty stream.
    C_NetMessage cut;
    cut.Attach(words, CTRL_MSG_TYPE_BITS + 3);
    CHECK(ReadControllerMessageType(cut) == CTRL_MSG_USE_OBJECT);
    CHECK(ReadControllerMessageType(cut) == CTRL_MSG_END && !cut.IsValid());
    C_NetMessage empty;
    CHECK(ReadControllerMessageType(empty) == CTRL_MSG_END);
}

void TestCutShort()
{
    // Every type followed by noise, cut at every length.
    uint32_t noise = 0x12345678;
    for (int type = 0; type < 1 << CTRL_MSG_TYPE_BITS; ++type) {
        if (type == CTRL_MSG_EQUIPMENT)
            continue;                                   // (the soldier's state is read elsewhere)
        for (uint32_t bits = 0; bits <= 512; ++bits) {
            uint32_t words[16];
            for (uint32_t &word : words)
                word = noise = noise * 1664525 + 1013904223;
            words[0] = (words[0] & ~0x1Fu) | static_cast<uint32_t>(type);
            C_NetMessage msg;
            msg.Attach(words, bits);
            g_itemsAsked = 0;
            const bool ends = ReadAll(msg) >= 0;
            if (!ends)
                std::printf("type %d cut at %u bits:\n", type, bits);
            CHECK(ends);
        }
    }
}

void TestInventoryCheck()
{
    const auto write = [](C_BitStream &stream, uint32_t code, uint32_t uid) {
        stream.WriteBits(code, 3);
        stream.WriteBits(1, 32);
        stream.WriteBits(uid, 32);
    };
    uint32_t words[16] = {};
    C_BitStream writer(words, sizeof words * 8);
    write(writer, 2, 100);
    write(writer, 3, 101);
    const uint32_t items = writer.BitPosition();
    writer.WriteBits(7, 3);
    const uint32_t whole = writer.BitPosition();

    S_MsgInventoryCheck message;
    message.human = reinterpret_cast<C_Human *>(g_human);
    const auto read = [&](uint32_t bits) {
        C_NetMessage msg;
        msg.Attach(words, bits);
        g_itemsAsked = g_printed = 0;
        message.Read(msg);
        return msg.IsValid();
    };
    CHECK(read(whole) && g_itemsAsked == 2 && g_printed == 2);
    // Without its end: the items that are whole, and no more.
    CHECK(!read(items) && g_itemsAsked == 2 && g_printed == 2);
    CHECK(!read(items - 1) && g_itemsAsked == 1 && g_printed == 1);
    CHECK(!read(0) && g_itemsAsked == 0);
}

}  // namespace

int main()
{
    // The players' quantisation (sender 0, recipient 1): 2 km around the origin in steps of 1 cm.
    static S_NetQuantization table[2];
    const S_vector4 span{2000.0f, 2000.0f, 2000.0f, 0.0f}, from{-1000.0f, -1000.0f, -1000.0f, 0.0f},
        step{0.01f, 0.01f, 0.01f, 0.0f};
    for (S_NetQuantization &q : table)
        q.Setup(span, from, step, 0);
    g_netPlayerTable = reinterpret_cast<S_NetPlayer *>(table);
    g_netPlayerCount = 2;

    TestType();
    TestInventoryCheck();
    TestCutShort();
    Finish();
}
