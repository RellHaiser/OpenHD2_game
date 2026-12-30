"""Translate the campaigns' missions of a folder GameData, its Gamedata00.gdt and so on and its miss_itm.def, into OpenHD2's
campaigns.toml (docs/Data_Tables.md).

    python convert_campaigns.py GameData campaigns.toml                    all of them
    python convert_campaigns.py GameData campaigns.toml --base StockData   only what is different from another folder's

A folder needs only the files that a mod has. campaigns.toml changes missions and operations that are there: it has no other steps of a
campaign, no more missions and no more campaigns, which it is said for. Those are for a campaign of one's own (docs/Custom_Campaigns.md).

What is written is read back and compared with the files first. All of them is the game's data, and what a mod changes the mod's:
neither belongs into this repository.

Python 3.11 or later.
"""
import json
import re
import struct
import sys

from tables_common import arguments, chunks, difference, save, sections_of

# As campaign.cpp's.
ROOT, VERSION, CHILDREN = 1, 3, 5
OPERATION, MISSION, VIDEO, SCREEN, PLAY = 0x3C, 0x32, 0x0A, 0x14, 0x1E
STEPS = {OPERATION: "operation", MISSION: "mission", VIDEO: "film", SCREEN: "screen", PLAY: "play"}
VIDEO_FILE, VIDEO_BRIEFING = 0x0B, 0x0D
SCREEN_KIND, SCREEN_BACK, SCREEN_ITEM, SCREEN_DIARY = 0x15, 0x16, 0x18, 0x19
OBJECTIVE, OBJECTIVE_ID, OBJECTIVE_BONUS = 0x28, 0x29, 0x2B
MISSION_ID, MISSION_TUTORIAL, MISSION_IMAGE, MISSION_NAME, MISSION_TEXTS = 0x33, 0x34, 0x35, 0x36, 0x37
OPERATION_ID = 0x3D
EQUIPMENT_CHANGE = 4
EQUIPMENT = (3, EQUIPMENT_CHANGE)
# As loadout_presets.cpp's.
RECORDS, CAMPAIGN_RECORDS, SLOTS = 120, 30, 10
ITEMS, MOST = 0x8000, 100000


def number(parts, identity, form="<i", without=0):
    data = parts.get(identity, b"")
    return struct.unpack_from(form, data)[0] if len(data) >= struct.calcsize(form) else without


def file_text(data, where, problems):
    name = data.split(b"\0")[0]
    if len(name) > 63 or not all(0x20 <= c < 0x7F for c in name):
        problems.append(f"{where}: a file's name has more than 63 characters or other than plain ones: left out")
        return '""'
    return json.dumps(name.decode("ascii"))


def children(parts, where, problems):
    return chunks(parts.get(CHILDREN, b""), where, problems)


def step_text(identity, content):
    """What campaigns.toml cannot change of a step."""
    if identity != SCREEN:
        return STEPS.get(identity, hex(identity))
    parts = dict(chunks(content, "", []))
    return f"screen {number(parts, SCREEN_KIND)}{' back' * bool(number(parts, SCREEN_BACK, '<B'))}{parts.get(SCREEN_DIARY, b'').hex()}"


def films(steps, where, problems):
    """The first briefing and the first other film as TOML, "" for none; the steps without them, which nothing changes."""
    found, rest = {True: '""', False: '""'}, []
    for identity, content in steps:
        parts = dict(chunks(content, where, problems)) if identity == VIDEO else {}
        briefing = bool(number(parts, VIDEO_BRIEFING, "<B"))
        if identity == VIDEO and found[briefing] == '""':
            found[briefing] = file_text(parts.get(VIDEO_FILE, b""), where, problems)
        else:
            rest.append(step_text(identity, content))
    return found[True], found[False], rest


def read_items(content, where, problems):
    """Of these screens' chunks: {item: TOML}. One listed twice is added up, as the game does."""
    amounts = {}
    for identity, data in content:
        if identity != SCREEN_ITEM or len(data) < 13:
            continue
        item, count, ammo, rounds = struct.unpack_from("<3iB", data)
        if not 0 <= item < ITEMS or not 0 <= count <= MOST or ammo != -1:
            problems.append(f"{where}: {count} of the item {item} with ammunition of {ammo} cannot be: left out")
            continue
        amounts.setdefault(item, [0, 0])[1 if rounds else 0] += count
    return {str(item): str(things) if not rounds else f"[{things}, {rounds}]" for item, (things, rounds) in sorted(amounts.items())}


def read_mission(content, where, problems):
    found = chunks(content, where, problems)
    parts = dict(found)
    texts = parts.get(MISSION_TEXTS, b"").ljust(16, b"\0")
    briefing, movie, steps = films(children(parts, where, problems), where, problems)
    objectives = [dict(chunks(data, where, problems)) for identity, data in found if identity == OBJECTIVE]
    values = {
        "folder": file_text(parts.get(MISSION_NAME, b""), where, problems), "image": file_text(parts.get(MISSION_IMAGE, b""), where, problems),
        "name_text": str(number(parts, MISSION_ID)), "loading_text": str(struct.unpack_from("<i", texts)[0]),
        "title_text": str(struct.unpack_from("<i", texts, 4)[0]), "tutorial": "true" if number(parts, MISSION_TUTORIAL, "<B") else "false",
        "briefing": briefing, "movie": movie,
        "objectives": json.dumps([number(one, OBJECTIVE_ID) for one in objectives]),
        "bonus_objectives": json.dumps([place for place, one in enumerate(objectives) if number(one, OBJECTIVE_BONUS, "<B")]),
    }
    screens = [chunks(data, where, problems) for identity, data in children(parts, where, problems) if identity == SCREEN]
    kinds = [number(dict(screen), SCREEN_KIND) for screen in screens]
    equipment = next((place for place, kind in enumerate(kinds) if kind in EQUIPMENT), None)
    if equipment is not None:
        items = screens[equipment]
        other = [part for place, screen in enumerate(screens) if place != equipment for part in screen if part[0] == SCREEN_ITEM]
        # (The game takes them from any screen when the mission is played on its own, and in the campaign only from the first equipment
        # screen of an operation: beside another kind they may go there.)
        if other and kinds[equipment] == EQUIPMENT_CHANGE:
            items = items + other
        elif other:
            problems.append(f"{where} has items on a screen that is not its first equipment screen: left out")
        values["items"] = read_items(items, f"{where}.items", problems)
    # (A text of -1 is none: the file has nothing to say of it.)
    return {key: value for key, value in values.items() if value != "-1"}, steps


def read_campaign(path, where, problems):
    """(its values, its steps)"""
    content = next((content for identity, content in chunks(path.read_bytes(), "the file", problems) if identity == ROOT), None)
    if content is None:
        raise SystemExit(f"{path}: not a campaign, or one of an older form that this does not read")
    operations, missions, steps = {}, {}, []
    videos = '""'
    for identity, data in children(dict(chunks(content, where, problems)), where, problems):
        if identity != OPERATION:
            if identity == VIDEO and videos == '""':
                videos = file_text(dict(chunks(data, where, problems)).get(VIDEO_FILE, b""), where, problems)
            else:
                steps.append(step_text(identity, data))
            continue
        parts = dict(chunks(data, where, problems))
        place = f"{where}.operations.{len(operations)}"
        inner = children(parts, place, problems)
        _, intro, rest = films([step for step in inner if step[0] != MISSION], place, problems)
        operations[str(len(operations))] = {"name_text": str(number(parts, OPERATION_ID)), "intro": intro}
        for step, mission in inner:
            if step == MISSION:
                values, own = read_mission(mission, f"{where}.missions.{len(missions)}", problems)
                missions[str(len(missions))] = values
                rest.append(own)
        steps.append(rest)
    return {"outro": videos, "operations": operations, "missions": missions}, steps


def read_mission_items(path, problems):
    """miss_itm.def: {record: {"required": {item: count}, "kits": TOML}}"""
    data = path.read_bytes()
    version = struct.unpack_from("<i", data)[0]
    at = 8 + (0x3C if version == 1 else 200)
    count = struct.unpack_from("<i", data, at)[0]
    at += 4
    records = {}
    for record in range(min(count, RECORDS)):
        there = struct.unpack_from("<i", data, at)[0]
        at += 4
        if not there:
            continue
        slots = struct.unpack_from("<i", data, at + 4)[0]
        at += 8
        kits = list(struct.iter_unpack("<3i", data[at:at + 12 * slots]))[:SLOTS]
        at += 12 * slots
        required = struct.unpack_from("<i", data, at)[0]
        at += 4
        items = {}
        for item, amount in struct.iter_unpack("<2i", data[at:at + 8 * required]):
            if 0 <= item < ITEMS and 1 <= amount <= MOST:
                items.setdefault(str(item), str(amount))
            else:
                problems.append(f"miss_itm.def, {record}: {amount} of the item {item} cannot be: left out")
        at += 8 * required
        while kits and kits[-1] == (-1, -1, -1):
            kits.pop()
        records[record] = {"required": items, "kits": json.dumps(kits)}
    return records


def read_folder(folder, problems):
    """({campaign: (values, steps)}, miss_itm.def's records or None)"""
    if not folder.is_dir():
        raise SystemExit(f"{folder} is not a folder")
    campaigns = {}
    for path in sorted(folder.iterdir()):
        if not re.fullmatch(r"gamedata\d\d\.gdt", path.name.lower()):
            continue
        name = str(int(path.stem[-2:]))
        campaigns[name] = read_campaign(path, f"campaigns.{name}", problems)
    items = next((path for path in folder.iterdir() if path.name.lower() == "miss_itm.def"), None)
    return campaigns, read_mission_items(items, problems) if items else None


def with_items(missions, records, campaign):
    """The missions' values with miss_itm.def's."""
    if records is None:
        return missions
    first = int(campaign) * CAMPAIGN_RECORDS
    none = {"required": {}, "kits": "[]"}
    return {mission: values | (records.get(first + int(mission), none) if int(mission) < CAMPAIGN_RECORDS else {}) for mission, values in missions.items()}


def main():
    args = arguments("Gamedata00.gdt and so on, a folder,", "campaigns", has_names=False, folder="GameData\\")
    problems = []
    campaigns, records = read_folder(args.table, problems)
    old_campaigns, old_records = read_folder(args.base, []) if args.base else ({}, None)
    sections = {}
    gone = {"items": "false", "required": "false"}
    # (A mod with a miss_itm.def alone: the missions are the other folder's.)
    for name in sorted(campaigns.keys() | old_campaigns.keys()):
        own = name in campaigns
        values, steps = campaigns.get(name) or old_campaigns[name]
        values = values | {"missions": with_items(values["missions"], records if records is not None else old_records, name)}
        if args.base:
            if name not in old_campaigns:
                problems.append(f"campaigns.{name}: the other folder has none, and a file cannot make one")
                continue
            old, old_steps = old_campaigns[name]
            old = old | {"missions": with_items(old["missions"], old_records, name)}
            if own and steps != old_steps:
                problems.append(f"campaigns.{name} has other steps (missions, screens, films in other places) than the other folder's: "
                                "only its missions and operations of the same places are compared")
            for part in ("missions", "operations"):
                values[part] = {key: value for key, value in values[part].items() if key in old[part]}
            values = difference(values, old, gone)
        sections |= sections_of(("campaigns", name), values)
    missions = len({path[:4] for path in sections if len(path) > 3 and path[2] == "missions"})
    return save(args, "convert_campaigns.py", "missions", sections, problems, missions)


if __name__ == "__main__":
    sys.exit(main())
