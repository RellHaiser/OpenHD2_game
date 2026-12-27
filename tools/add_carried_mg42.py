"""Puts the carried MG 42 (tools/build_mg42.py) into the original game's tables.

    python tools/add_carried_mg42.py FROM/Tables TO/Tables

Reads items.sav and FpvAnims.sav of a game that has the carried MG 34 (item 309, tools/build_mg34.py) and writes both with item ITEM
added: the MG 34 with the MG 42's name, picture, text, sound, weight and ammunition, and its first-person animations with a
reload of its own. The game's MG 42 belt (216) becomes one a soldier has room for, as the MG 34's (201) is. All else stays.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from add_mounted_mg34 import AMMO, CARRIED_MG34, FULL, IMAGE, MG34_BELT, MG42, MG42_BELT, NAME, NAME_SIZE, SHOT_SOUND, TEXT, WEIGHT, read_slots  # noqa: E402

ITEM = 362
FPV_MODEL, MODEL, POUCH, TEAM, VELOCITY, SHORT_NAME = 8, 48, 68, 132, 188, 216      # in a slot, as those of add_mounted_mg34.py
GUN_AND_DRUM, MUZZLE_VELOCITY = 13.83, 755.0
ANIMATIONS, FIRST = 0x3039, 100                      # FpvAnims.sav: its chunk, and the number of item 0's


def add_item(data):
    slots, filler = read_slots(data)
    assert len(slots[CARRIED_MG34]) == FULL and slots[CARRIED_MG34][MODEL:MODEL + 7] == b'w_mg34\0', 'no carried MG 34'
    assert len(slots[ITEM]) == 4 or slots[ITEM][MODEL:MODEL + 7] == b'w_mg42\0', 'slot %d is taken' % ITEM
    assert len(filler) >= FULL - len(slots[ITEM]) and len(set(filler)) <= 1, 'no room behind the slots'
    new = bytearray(slots[CARRIED_MG34])
    for offset, size in ((IMAGE, 20), (TEXT, 4), (SHOT_SOUND, 4)):
        new[offset:offset + size] = slots[MG42][offset:offset + size]
    for offset, size, text in ((NAME, NAME_SIZE, b'MG 42'), (MODEL, 20, b'w_mg42'), (FPV_MODEL, 20, b'w_mg42FPV'), (SHORT_NAME, 8, b'mg42')):
        new[offset:offset + size] = text.ljust(size, b'\0')
    for offset, value in ((WEIGHT, GUN_AND_DRUM), (VELOCITY, MUZZLE_VELOCITY)):
        struct.pack_into('<f', new, offset, value)
    struct.pack_into('<I', new, AMMO, MG42_BELT)
    slots[ITEM] = bytes(new)
    belt = bytearray(slots[MG42_BELT])
    for offset in (WEIGHT, POUCH, TEAM):
        belt[offset:offset + 4] = slots[MG34_BELT][offset:offset + 4]
    slots[MG42_BELT] = bytes(belt)
    body = b''.join(slots)
    return body + (filler[:1] or b'\xcd') * (len(data) - len(body))


def add_animations(data):
    number, size = struct.unpack_from('<HI', data)
    assert (number, size) == (ANIMATIONS, len(data)), 'not an FpvAnims.sav'
    chunks, at = {}, 6
    while at < size:
        number, length = struct.unpack_from('<HI', data, at)
        chunks[number] = data[at:at + length]
        at += length
    copy = chunks[FIRST + CARRIED_MG34]
    assert copy.count(b'#FPVmg34Reload') == 1
    chunks[FIRST + ITEM] = struct.pack('<H', FIRST + ITEM) + copy[2:].replace(b'#FPVmg34Reload', b'#FPVmg42Reload')
    body = b''.join(chunks[n] for n in sorted(chunks))
    return struct.pack('<HI', ANIMATIONS, 6 + len(body)) + body


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    for name, change in (('items.sav', add_item), ('FpvAnims.sav', add_animations)):
        with open(os.path.join(sys.argv[1], name), 'rb') as f:
            data = change(f.read())
        with open(os.path.join(sys.argv[2], name), 'wb') as f:
            f.write(data)
        print('%s: item %d' % (name, ITEM))


if __name__ == '__main__':
    main()
