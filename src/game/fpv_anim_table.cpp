// The table of the first-person view's animations (see fpv_anim_table.h).
#include "game/fpv_anim_table.h"

#include <algorithm>
#include <functional>

#include "common/chunk.h"
#include "game/data_tables.h"
#include "game/compat_112.h"
#include "game/table_check.h"

namespace fpv_anim_table {

namespace {

using namespace table_check;
using toml_file::S_Value;

const char *const ANIM_TABLE_FILE = "tables\\FpvAnims.sav";

// tables\FpvAnims.sav: 0x3039 { 100 + item type { 2000 + event (13 of them) { a variant (4 at
// most) { 1000 { the animation's file }, int ratio } } } }.
enum : uint16_t {
    CHUNK_FPV_ANIMS = 0x3039,
    CHUNK_FPV_ITEM_BASE = 100,
    CHUNK_FPV_EVENT_BASE = 2000,
    CHUNK_FPV_ANIM_FILE = 1000,
};

// The events' names in the file, by E_FpvEvent.
const char *const EVENT_NAMES[] = {
    "idle", "idle_empty", "fire", "fire_last", "aim_fire", "aim_fire_last", "reload", "jammed", "draw", "put_away", "put_away_empty",
    "aim_in", "aim_out",
};
static_assert(sizeof EVENT_NAMES / sizeof *EVENT_NAMES == FPV_EVENT_COUNT);

constexpr size_t LONGEST_FILE = 63;

int EventNumber(const std::string &name)
{
    const auto *found = std::find(std::begin(EVENT_NAMES), std::end(EVENT_NAMES), name);
    return found != std::end(EVENT_NAMES) ? static_cast<int>(found - EVENT_NAMES) : -1;
}

// --- checking

bool IsFile(const S_Value &value)
{
    return IsName(value, LONGEST_FILE) && !value.text.empty();
}

// {file = "a.i3d", up_to = 70}
bool IsShare(const S_Value &value)
{
    const S_Value *file = value.Find("file"), *upTo = value.Find("up_to");
    return value.kind == toml_file::TABLE && value.entries.size() == 2 && file && IsName(*file, LONGEST_FILE) && upTo &&
           upTo->kind == toml_file::INTEGER && IsNumberIn(*upTo, 0.0f, 100.0f);
}

bool IsEvent(const S_Value &value)
{
    if (value.kind == toml_file::TEXT)
        return IsName(value, LONGEST_FILE);
    return value.kind == toml_file::ARRAY && value.elements.size() <= static_cast<size_t>(VARIANTS) &&
           (std::all_of(value.elements.begin(), value.elements.end(), IsFile) ||
            std::all_of(value.elements.begin(), value.elements.end(), IsShare));
}

void CheckItems(S_Value &layer, Problems &problems)
{
    Keep(layer, [&](const std::string &section, S_Value &items) {
        if (section != "items") {
            Say(problems, items, section, "is not known");
            return false;
        }
        if (!IsTable(items, section, problems))
            return false;
        Keep(items, [&](const std::string &number, S_Value &item) {
            const std::string name = section + "." + number;
            if (EntryNumber(number, MAX_ITEM_TYPES) < 0) {
                Say(problems, item, name, "is not an item: 0 to " + std::to_string(MAX_ITEM_TYPES - 1));
                return false;
            }
            if (!IsTable(item, name, problems))
                return false;
            Keep(item, [&](const std::string &key, S_Value &value) {
                if (key == "like") {
                    return IsRight(value.kind == toml_file::INTEGER && IsNumberIn(value, 0.0f, MAX_ITEM_TYPES - 1), value, name + ".like",
                                   "an item's number", problems);
                }
                if (EventNumber(key) >= 0) {
                    return IsRight(IsEvent(value), value, name + "." + key,
                                   "a file (\"\" for none), a list of 1 to 4 files that are played alike, or one as "
                                   "[{file = \"a.i3d\", up_to = 70}, {file = \"b.i3d\", up_to = 100}]", problems);
                }
                Say(problems, value, name + "." + key, "is not known");
                return false;
            });
            return true;
        });
        return true;
    });
}

// --- taking over

S_Event EventOf(const S_Value &value)
{
    S_Event event;
    if (value.kind == toml_file::TEXT) {
        event.files[0] = value.text;
        event.ratios[0] = value.text.empty() ? 0 : 100;
        return event;
    }
    const int count = static_cast<int>(value.elements.size());
    for (int i = 0; i < count; ++i) {
        const S_Value &one = value.elements[static_cast<size_t>(i)];
        event.files[i] = one.kind == toml_file::TEXT ? one.text : one.Find("file")->text;
        event.ratios[i] = one.kind == toml_file::TEXT ? 100 * (i + 1) / count : static_cast<int>(one.Find("up_to")->integer);
    }
    return event;
}

}  // namespace

void ReadOriginal(Items &items)                         // 0x00490c80 (its reading)
{
    C_chunk chunk;
    if (!chunk.Open(ANIM_TABLE_FILE, false)) {
        // (The original formats "C_FirstPersonView: LoadAnimTable : Could not open file ..." and
        // drops it.)
        chunk.Close();
        return;
    }
    uint16_t id = 0xFFFF;
    chunk.Descend(id);
    if (id != CHUNK_FPV_ANIMS) {
        chunk.Close();
        return;
    }
    // Quirks kept: one chunk id for every level (a Descend that fails leaves the last one read); a
    // variant whose first chunk is not 1000 leaves the reader a level too deep, and below the items
    // the reader goes on while the size left is not 0 (then negative too: HasMore).
    // (What a chunk is goes by its level, not its id: item 900's is 1000, as an animation's file, and
    // the items 1900 to 1912 have the events' ids.)
    while (chunk.RemainingSize() > 0) {
        chunk.Descend(id);
        const int item = id - CHUNK_FPV_ITEM_BASE;
        // Fix: an item without all 13 event chunks ends where its chunk does. (The original reads 13 in
        // any case, the items after it as this one's events, and those are lost.)
        for (int e = 0; e < FPV_EVENT_COUNT && chunk.RemainingSize() > 0; ++e) {
            chunk.Descend(id);
            if (chunk.HasMore()) {
                const int event = id - CHUNK_FPV_EVENT_BASE;
                for (int variant = 0; variant < VARIANTS && chunk.HasMore(); ++variant) {
                    chunk.Descend(id);
                    if (chunk.HasMore()) {
                        chunk.Descend(id);
                        if (id == CHUNK_FPV_ANIM_FILE && chunk.HasMore()) {
                            // Fix: the original writes wherever the chunk ids point.
                            if (item >= 0 && item < MAX_ITEM_TYPES && event >= 0 && event < FPV_EVENT_COUNT) {
                                S_Event &anim = items[item].events[event];
                                char file[1000];
                                chunk.ReadString(file, sizeof file);
                                chunk.Ascend();
                                anim.files[variant] = file;
                                chunk.Read(&anim.ratios[variant], sizeof(int));
                            }
                        }
                    }
                    chunk.Ascend();
                }
            }
            chunk.Ascend();
        }
        chunk.Ascend();
    }
    chunk.Ascend();
    chunk.Close();
}

void Change(Items &items, std::vector<std::string> &problems)
{
    const S_Value values = data_tables::Read("fpv_animations", &CheckItems, problems);
    const S_Value *changes = values.Find("items");
    if (!changes)
        return;
    enum E_State { NOT_YET, UNDER_WAY, DONE };
    std::map<int, E_State> states;
    // (One that is like another has what the other has in the end: that one first.)
    const std::function<void(int)> change = [&](int number) {
        const std::string key = std::to_string(number);
        const S_Value *entry = changes->Find(key);
        if (!entry || states[number] != NOT_YET)
            return;
        states[number] = UNDER_WAY;
        if (const S_Value *like = entry->Find("like")) {
            const int other = static_cast<int>(like->integer);
            change(other);
            const auto found = items.find(other);
            if (states[other] == UNDER_WAY)
                Say(problems, *like, "items." + key + ".like", "goes round in a circle");
            else if (found != items.end())
                items[number] = S_Item(found->second);
            else if (!changes->Find(std::to_string(other)))     // (else it has been said of that one)
                Say(problems, *like, "items." + key + ".like", "is an item without first-person animations");
        }
        for (const toml_file::S_Entry &value : entry->entries) {
            const int event = EventNumber(value.key);
            if (event >= 0)
                items[number].events[event] = EventOf(value.value);
        }
        states[number] = DONE;
    };
    for (const toml_file::S_Entry &entry : changes->entries)
        change(EntryNumber(entry.key, MAX_ITEM_TYPES));
}

}  // namespace fpv_anim_table
