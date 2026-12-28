"""Translate the map list of network games, mpmaplist.txt, into OpenHD2's maps.toml (docs/Data_Tables.md).

    python convert_maps.py mpmaplist.txt maps.toml                    every map
    python convert_maps.py mpmaplist.txt maps.toml --base stock.txt   only what is different from another list

With --base, a new map gets `like` when another one allows nearly the same items, and what is changed alike in every map goes into
every_map, so that it counts for the maps of other mods too. Read the result before you use it.

What is written is put together again and compared with the list first. All of a list is the game's data, and what a mod changes
the mod's: neither belongs into this repository.

Python 3.11 or later.
"""
import json
import re
import sys

from tables_common import arguments, save

# As mp_map_list.cpp's.
STYLES = {"deathmatch": "deathmatch", "teamplay": "occupation", "hd2multiplayer": "objectives", "cooperative": "cooperative"}
TYPES = tuple(STYLES.values())
ITEMS, MOST_ITEMS, LONGEST_NAME = 0x8000, 255, 63
BYTE, SHORT, PERCENT = 254, 32767, 100
SIDES = ("allied", "axis")

TAG = re.compile(r"<(/?)([^\s/>]+)([^>]*?)(/?)>", re.S)
ATTRIBUTE = re.compile(r'\s*([^\s=]+)\s*=[^"]*"([^"]*)"', re.S)


def number(text, none=-1):
    """As C's atoi; `none` when there is no text."""
    if text is None:
        return none
    found = re.match(r"\s*([+-]?\d+)", text)
    return int(found[1]) if found else 0


def elements(path):
    """The list's elements after MAP_LIST in their order: (name, attributes, text)."""
    text = re.sub(r"<!--.*?-->", "", path.read_text(encoding="latin-1"), flags=re.S)
    text = re.sub(r"^\s*<\?.*?\?>", "", text, flags=re.S)
    found, opened = [], []
    for tag in TAG.finditer(text):
        closing, name, attributes, empty = tag.groups()
        if closing:
            if not opened or opened.pop() != name:
                raise SystemExit(f"{path}: </{name}> in line {text.count(chr(10), 0, tag.start()) + 1} closes nothing: the game does not read such a list")
            if not opened:
                break
            continue
        content = text[tag.end():].split("<", 1)[0] if not empty else ""
        found.append((name, dict(ATTRIBUTE.findall(attributes)), content))
        if not empty:
            opened.append(name)
    if opened or not found or found[0][0] != "MAP_LIST":
        raise SystemExit(f"{path}: not a map list")
    return found[1:]


def within(value, largest, where, problems):
    kept = min(max(value, -1), largest)
    if kept != value:
        problems.append(f"{where}: {value} is not from -1 to {largest}: {kept} in its place")
    return kept


def is_plain(name):
    return 0 < len(name) <= LONGEST_NAME and all(" " <= c <= "~" and c != '"' for c in name)


def read_objective(attributes, where, problems):
    side = attributes.get("side")
    side = "allied" if side is None else side.lower() if side.lower() in SIDES else "none"
    objective = {"allied_text": number(attributes.get("allied_text")), "axis_text": number(attributes.get("axis_text")),
                 "points": number(attributes.get("value"))}
    if attributes.get("type", "").lower() == "vip":
        objective["vip_uniform"] = number(attributes.get("vip_uniform_id"))
    return {key: within(value, SHORT, f"{where}.{key}", problems) for key, value in objective.items()} | {"side": side}


def add_item(items, item, count, ammunition, where, problems):
    if not 0 <= item < ITEMS:
        problems.append(f"{where} allows the item {item}, which is not from 0 to {ITEMS - 1}: left out")
    elif item in items:
        problems.append(f"{where} allows the item {item} twice: the first counts")
    else:
        items[item] = tuple(within(value, BYTE, f"{where}, item {item}", problems) for value in (count, ammunition))


def read_list(path, problems):
    """{(game type, name): the map}, in the list's order."""
    maps, game_type, current, where = {}, None, None, ""
    old_items = False
    for name, attributes, text in elements(path):
        if name == "GAMESTYLE" and attributes.get("type") in STYLES:
            game_type = STYLES[attributes["type"]]
        elif name == "MAP" and game_type:
            current = {"directory": attributes.get("dir", ""), "frontline": attributes.get("mode", "").lower() == "frontline",
                       "description": within(number(attributes.get("desc")), SHORT, "a description", problems),
                       "aircraft": dict.fromkeys(SIDES, -1), "balance": dict.fromkeys(SIDES, -1),
                       "objectives": [], "presets": [], "items": {}}
            title = attributes.get("name", "")
            where = f"{game_type}.{json.dumps(title)}"
            if not is_plain(title) or not is_plain(current["directory"]):
                problems.append(f"{where}: its name or its directory is empty, has more than {LONGEST_NAME} characters or other than plain "
                                "ones: left out")
                continue
            same = next((key for key in maps if key[0] == game_type and key[1].lower() == title.lower()), None)
            if same:
                problems.append(f"{where} is there twice: the last counts")
                del maps[same]
            maps[(game_type, title)] = current
        elif name == "OBJECTIVE":
            if current:
                current["objectives"].append(read_objective(attributes, f"{where}.objectives", problems))
        elif name in ("AIRCRAFTATACK", "BALANCED"):
            if name == "BALANCED" and not all(side in attributes for side in SIDES):
                problems.append(f"{where}: BALANCED is short of a side, where the game stops reading")
                break
            key, largest = ("aircraft", BYTE) if name == "AIRCRAFTATACK" else ("balance", PERCENT)
            for side in SIDES:
                if current and side in attributes:
                    current[key][side] = within(number(attributes[side]), largest, f"{where}.{key}.{side}", problems)
        elif name == "ALLOWEDITEMS":
            old_items = "version" not in attributes or attributes["version"].strip(" 0.") == ""
            if old_items and current:
                for item in text.split():
                    add_item(current["items"], number(item), -1, -1, where, problems)
        elif name == "ITEM":
            if current and not old_items:
                add_item(current["items"], *(number(attributes.get(key)) for key in ("item_id", "item_num", "ammo_num")), where, problems)
        elif name == "ALLOWEDPRESETS":
            if current:
                current["presets"] = re.findall('"([^"]*)"', text)
                if re.sub('"[^"]*"', "", text).strip() or not all(map(is_plain, current["presets"])):
                    problems.append(f"{where}: its presets have something other than plain names between quotes, which is left out")
                    current["presets"] = [preset for preset in current["presets"] if is_plain(preset)]
        elif name != "ZONEGRAPH":
            problems.append(f"{name} after {where or 'the start'} is not known: the game stops reading there")
            break
    for key, entry in maps.items():
        if len(entry["items"]) > MOST_ITEMS:
            problems.append(f"{key[0]}.{json.dumps(key[1])} allows {len(entry['items'])} items: the game takes {MOST_ITEMS}")
    return maps


def changed_items(items, changes):
    """As the game changes them: what is there keeps its place, a new one comes before the first of a higher number. None: not allowed."""
    result = [(item, changes.get(item, value)) for item, value in items.items() if changes.get(item, value) is not None]
    for item in sorted(changes.keys() - items.keys()):
        if changes[item] is not None:
            result.insert(next((i for i, other in enumerate(result) if other[0] > item), len(result)), (item, changes[item]))
    return dict(result)


def item_changes(items, wanted):
    return {item: wanted.get(item) for item in sorted(items.keys() | wanted.keys()) if items.get(item) != wanted.get(item)}


def item_text(value):
    return "false" if value is None else str(value[0]) if value[1] == -1 else f"[{value[0]}, {value[1]}]"


def objectives_text(objectives):
    if not objectives:
        return "[]"
    lines = [", ".join(f"{key} = {json.dumps(value)}" for key, value in objective.items() if (key, value) != ("side", "allied"))
             for objective in objectives]
    return "[\n" + "".join(f"    {{{line}}},\n" for line in lines) + "]"


def map_values(entry, old):
    """What makes `entry` of `old`, but for its items."""
    values = {}
    if entry["directory"] != old["directory"]:
        values["directory"] = json.dumps(entry["directory"])
    if entry["description"] != old["description"]:
        values["description"] = str(entry["description"])
    if entry["frontline"] != old["frontline"]:
        values["frontline"] = json.dumps(entry["frontline"])
    for key in ("aircraft", "balance"):
        sides = [f"{side} = {entry[key][side]}" for side in SIDES if entry[key][side] != old[key][side]]
        if sides:
            values[key] = "{" + ", ".join(sides) + "}"
    if entry["presets"] != old["presets"]:
        values["presets"] = json.dumps(entry["presets"])
    if entry["objectives"] != old["objectives"]:
        values["objectives"] = objectives_text(entry["objectives"])
    return values


EMPTY = {"directory": "", "frontline": False, "description": -1, "aircraft": dict.fromkeys(SIDES, -1), "balance": dict.fromkeys(SIDES, -1),
         "objectives": [], "presets": [], "items": {}}


def alike(key, maps, base):
    """The map of the other list that allows nearly the same as the new one `key`: at most a third of the items is to be changed."""
    entry = maps[key]
    others = [(len(item_changes(maps[other]["items"], entry["items"])) + (maps[other]["presets"] != entry["presets"]), other[0] != key[0], place, other)
              for place, other in enumerate(base) if other in maps]
    best = min(others, default=None)
    return best[3] if best and best[0] * 3 <= len(entry["items"]) else None


def sections_of(maps, base, problems):
    sections = {}
    moved = []
    every = {}
    if base:
        # What is the same in all maps, and is new or other in more than one that was there.
        there = [key for key in maps if key in base]
        shared = set.intersection(*(set(entry["items"].items()) for entry in maps.values())) if maps else set()
        every = {item: value for item, value in sorted(shared) if sum(base[key]["items"].get(item) != value for key in there) > 1}
    if every:
        sections[("every_map", "items")] = {str(item): item_text(value) for item, value in every.items()}
    for key, entry in maps.items():
        name = f"{key[0]}.{json.dumps(key[1])}"
        old, start = (base or {}).get(key), {}
        if old:
            values = map_values(entry, old)
            start = changed_items(old["items"], every)
        else:
            other = alike(key, maps, base) if base else None
            values = {"directory": json.dumps(entry["directory"])}
            if other:
                values["like"] = json.dumps(other[1] if other[0] == key[0] and "." not in other[1] else ".".join(other))
                rules = maps[other]
                start = rules["items"]
                old = EMPTY | {rule: rules[rule] for rule in ("aircraft", "balance", "presets")}
            else:
                old = EMPTY
                start = changed_items({}, every)
            values |= {rule: value for rule, value in map_values(entry, old).items() if rule != "directory"}
        changes = item_changes(start, entry["items"])
        made = changed_items(start, changes)
        if made != entry["items"]:
            raise SystemExit(f"{name}: not the same when put together again: nothing written")
        if list(made) != list(entry["items"]):
            moved.append(name)
        if values:
            sections[key] = values
        if changes:
            sections[(*key, "items")] = {str(item): item_text(value) for item, value in changes.items()}
    if moved:
        problems.append(f"Items in another order (of two weapons with the same ammunition, the first one's amount counts): {', '.join(moved)}")
    gone = [key for key in base or {} if key not in maps]
    for key in gone:
        sections[key] = {"present": "false"}
    if gone:
        print(f"{len(gone)} maps of the other list are not in this one, and are taken out (present = false).")
    order = [key for key in base or {} if key in maps] + [key for key in maps if key not in (base or {})]
    if [[key for key in order if key[0] == game_type] for game_type in TYPES] != [[key for key in maps if key[0] == game_type] for game_type in TYPES]:
        print("The maps are in another order: new ones come after those of the other list.")
    return sections


def main():
    args = arguments("mpmaplist.txt", "maps", has_names=False, folder="")
    problems = []
    maps = read_list(args.table, problems)
    sections = sections_of(maps, read_list(args.base, []) if args.base else None, problems)
    return save(args, "convert_maps.py", "maps", sections, problems, len({path[:2] for path in sections if path[0] != "every_map"}))


if __name__ == "__main__":
    sys.exit(main())
