"""hd2mod schema against the game's own checks: every value that it allows is taken, every other one is refused. ctest runs it.

Usage: python tools/tests/test_hd2mod_schema.py HD2MOD FOLDER

The values are written into a mod, and hd2mod check, which reads the tables as the game does, says what is wrong with them.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tomllib

HD2MOD, WORK = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
GAME = os.path.join(WORK, "Game")
TABLES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "data", "tables")
DTA_PACK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "rw_data", "tools", "dta_pack.py")
# Those that the schema does not have yet. Take one out when it is described.
MISSING = {"animations", "cameras", "campaigns", "car_effects", "difficulty", "effects", "fire_support", "fpv_animations", "holsters", "keys",
           "loadouts", "maps", "missions", "morphs", "particles", "roster", "sounds", "speech", "tyres", "vehicle_types"}
FIRST_ITEM = 600                                        # of those made here: no item has the number
failed = 0


def check(what, right, shown=""):
    global failed
    print("%s %s" % ("ok    " if right else "FAILED", what))
    if not right:
        print("       " + str(shown).replace("\n", "\n       "))
        failed += 1


def run(*words):
    environment = {name: value for name, value in os.environ.items() if not name.startswith("RW_DATA_")}
    r = subprocess.run([HD2MOD, *words], capture_output=True, cwd=GAME, env=environment, timeout=60)
    return r.returncode, r.stdout.decode("utf-8"), r.stderr.decode("utf-8", "replace")


def toml(value):
    if isinstance(value, bool):
        return "true" if value else "false"
    if isinstance(value, str):
        return json.dumps(value)
    if isinstance(value, list):
        return "[" + ", ".join(toml(one) for one in value) + "]"
    if isinstance(value, dict):
        return "{" + ", ".join("%s = %s" % (json.dumps(key), toml(one)) for key, one in value.items()) + "}"
    return repr(value)


def step(field):
    """What is surely past a limit."""
    return 1 if field["type"] == "whole" else max(1.0, abs(field.get("max", 0)) / 100)


def right_ones(field):
    """Values without the list that the field may want, the smallest and the largest among them."""
    kind = field["type"]
    if kind == "flag":
        return [True, False]
    if kind in ("whole", "number"):
        least, most = (field["min"], field["max"]) if "min" in field else (-2147483648, 2147483647)
        return [least, most] + field.get("names", [])
    if kind == "text":
        return ["x" * field.get("min_length", 0), "x" * field.get("max_length", 200)] + ([] if field.get("plain") else ["Pistole für später"])
    if kind == "name":
        return list(field["names"])
    if kind == "color":
        return [0, 0xFFFFFFFF]
    assert kind == "item_text", kind
    return [1, "Pistol", {"english": "Pistol", "german": "Pistole"}]


def wrong_ones(field):
    kind = field["type"]
    if kind == "flag":
        return [1, "true"]
    if kind in ("whole", "number"):
        wrong = ["no_such_name", True]
        if "min" in field:
            wrong += [field["min"] - step(field), field["max"] + step(field)]
        return wrong + ([0.5, 2147483648] if kind == "whole" else [])
    if kind == "text":
        wrong = [1]
        if "max_length" in field:
            wrong.append("x" * (field["max_length"] + 1))
        if field.get("min_length"):
            wrong.append("x" * (field["min_length"] - 1))
        return wrong + (["für"] if field.get("plain") else [])
    if kind == "name":
        return ["no_such_name", 1]
    if kind == "color":
        return [-1, 0x100000000, "red"]
    return [True, "", {}, {"English": "Pistol"}]


def in_list(field, one):
    """A list of as many as the field wants, in its order, with this value."""
    order = field["list"].get("order")
    count = max(field["list"]["min"], 1)
    if order == "distinct":
        return [one] + [name for name in field["names"] if name != one][:count - 1]
    if order == "rising":
        return [field["min"], field["max"]]
    return [one] * count


def right_values(field):
    values = right_ones(field)
    if "list" not in field:
        return values
    wanted = field["list"]
    lists = [in_list(field, one) for one in values]
    if wanted.get("order") == "distinct":
        lists.append(field["names"][:wanted["max"]])
    elif wanted.get("order") != "rising":
        lists.append([values[0]] * wanted.get("max", 20))
    if wanted["min"] == 0:
        lists.append([])
    return lists + (values if wanted.get("single") else [])


def wrong_values(field):
    if "list" not in field:
        return wrong_ones(field) + [[right_ones(field)[0]]]
    wanted = field["list"]
    order, ones = wanted.get("order"), right_ones(field)
    lists = [[one] + in_list(field, ones[0])[1:] for one in wrong_ones(field)]
    if wanted["min"] > 0:
        lists.append(in_list(field, ones[0])[:-1])
    if "max" in wanted and order != "distinct":
        lists.append([ones[0]] * (wanted["max"] + 1))
    if order == "distinct":
        lists.append([ones[0]] * 2)
        if len(ones) > wanted["max"]:
            lists.append(ones[:wanted["max"] + 1])
    if order in ("rising", "not_falling"):
        lists.append([field["max"], field["min"]] + [field["max"]] * (wanted["min"] - 2))
    if order == "rising":
        lists.append([field["min"]] * 2)
    return lists + (wrong_ones(field) if wanted.get("single") else [ones[0]])


def places(schema, name):
    """Every table of the file that the schema has: its path, what it needs besides, and its fields."""
    item = FIRST_ITEM
    table = schema["tables"][name]
    entries = {one["path"]: one for one in table.get("entries", [])}
    for node in table["nodes"]:
        for path in node["paths"]:
            section = path.split(".*")[0] + ".*" if ".*" in path else None
            keys, needs = [None], []
            if section:
                entry = entries[section]
                keys = entry.get("names") or [entry["max"]]
                if name == "items" and section == "items.*":
                    keys = [item]
                    item += 1
                    when = node.get("when", {})
                    needs = [("record", when.get("record", "animated")), ("components", [when["components"]] if "components" in when else [])]
            for key in keys:
                yield path.replace("*", str(key)), section and section.replace("*", str(key)), needs, node["fields"]


def write(name, tables):
    """A file of (path, {key: value}); those of one path are put together."""
    together = {}
    for path, values in tables:
        together.setdefault(path, {}).update(values)
    text = "".join("[%s]\n%s\n" % (path, "".join("%s = %s\n" % (key, toml(value)) for key, value in values.items())) for path, values in together.items())
    with open(os.path.join(GAME, "Mods", "Test", "Tables", "OpenHD2", name + ".toml"), "w", encoding="utf-8", newline="\n") as file:
        file.write(text)
    return text


def said_of(name):
    """The problems that the game would say, each with the value it is about."""
    code, said, error = run("check", "Test")
    found = re.findall(r"^  Tables\\OpenHD2\\%s\.toml in Test, line (\d+): (\S+) (.*)$" % name, said, re.M)
    count = re.search(r"^(\d+) problems? ", said, re.M)
    if code not in (0, 1) or error or len(found) != (int(count[1]) if count else 0):
        check("%s: hd2mod check can be read" % name, False, "exit %d\n%s%s" % (code, said[:3000], error))
    return {path: what for _, path, what in found}


def test_table(schema, name):
    tested = 0
    for values_of, right in ((right_values, True), (wrong_values, False)):
        for turn in range(100):
            tables, expected, needed = [], set(), {}
            for path, entry, needs, fields in places(schema, name):
                needed.setdefault(entry, {}).update(needs)
                chosen = {}
                for field in fields:
                    values = values_of(field)
                    if turn < len(values) and not (right and field["key"] in needed[entry]):
                        chosen[field["key"]] = values[turn]
                        expected.add(path + "." + field["key"])
                if right and chosen.get("present") is False:
                    del chosen["present"]               # (Nothing else of it would be read.)
                if not right:
                    needs = [need for need in needs if need[0] not in chosen]
                if needs:
                    tables.append((entry, dict(needs)))
                tables.append((path, chosen))
            if not expected:
                break
            text = write(name, tables)
            said = said_of(name)
            tested += len(expected)
            if right:
                check("%s: right values, %d" % (name, turn + 1), not said, "\n".join("%s %s" % one for one in list(said.items())[:20]))
            else:
                missed = expected - set(said)
                # (An item whose record is refused is no new one: that is said of it, too.)
                more = {path for path in set(said) - expected if said[path] != 'is a new item and has no "record"'}
                check("%s: wrong values, %d" % (name, turn + 1), not missed and not more,
                      "\n".join(["taken: " + one for one in sorted(missed)[:20]] + ["%s %s" % (one, said[one]) for one in sorted(more)[:20]]))
            if failed > 20:
                print(text[:3000])
                return
    path, entry, needs, _ = next(places(schema, name))
    write(name, ([(entry, dict(needs))] if needs else []) + [(path, {"no_such_key": 1})])
    check("%s: an unknown key" % name, path + ".no_such_key" in said_of(name))
    os.remove(os.path.join(GAME, "Mods", "Test", "Tables", "OpenHD2", name + ".toml"))
    print("       %d values" % tested)


def unknown(schema, name):
    """What the built-in file has and the schema has not."""
    nodes = [(path.split("."), {field["key"] for field in node["fields"]}) for node in schema["tables"][name]["nodes"] for path in node["paths"]]

    def go(table, path):
        keys = [one for node, one in nodes if len(node) == len(path) and all(part in ("*", key) for part, key in zip(node, path))]
        for key, value in table.items():
            if any(key in one for one in keys):
                continue
            if isinstance(value, dict):
                yield from go(value, path + [key])
            else:
                yield ".".join(path + [key])

    with open(os.path.join(TABLES, name + ".toml"), "rb") as file:
        return list(go(tomllib.load(file), []))


def main():
    shutil.rmtree(GAME, ignore_errors=True)
    os.makedirs(os.path.join(GAME, "Mods", "Test", "Tables", "OpenHD2"))
    # (An archive of the game's, with its key: the mods come with the first one. Its items.sav has no items.)
    os.makedirs(os.path.join(WORK, "others", "Tables"), exist_ok=True)
    with open(os.path.join(WORK, "others", "Tables", "items.sav"), "wb") as file:
        file.write(bytes(0x3D860))
    subprocess.run([sys.executable, DTA_PACK, os.path.join(WORK, "others"), os.path.join(GAME, "Others.dta"), "--key", "Others.dta",
                    "--compression", "lzss", "--workers", "1"], check=True, capture_output=True)
    code, text, error = run("schema")
    schema = json.loads(text)
    check("schema: it is made", code == 0 and not error and schema["interface"] == 1, error)
    tables = {name[:-5] for name in os.listdir(TABLES) if name.endswith(".toml")}
    check("schema: every table but those known to be missing", set(schema["tables"]) == tables - MISSING, sorted(set(schema["tables"]) ^ (tables - MISSING)))
    for name in sorted(schema["tables"]):
        check("%s: every key of the built-in file" % name, not unknown(schema, name), unknown(schema, name))
        test_table(schema, name)
    weapon = next(node for node in schema["tables"]["items"]["nodes"] if node["paths"] == ["items.*.firearm"])
    fields = {field["key"]: field for field in weapon["fields"]}
    check("items: what a value refers to", fields["shot_sound"].get("ref") == "sound" and fields["effect"].get("ref") == "effect" and "ref" not in fields["damage"])
    check("items: where the original has it", fields["attack_delay"]["original"] == {"offset": 0x14, "as": "float32"} and "original" not in fields["flare"])
    print("%d failed" % failed)
    return failed != 0


if __name__ == "__main__":
    sys.exit(main())
