"""Builds the MG 42s: the carried one, a new weapon, and the stationary ones, which take the places of the game's own.

    blender -b --factory-startup -P tools/build_mg42.py -- --glb DIR --game MODELS --out DIR [--stage STAGES] [--size N]

    fpv, world, picture     w_mg42FPV, w_mg42 and the inventory's picture: light, on its bipod, with the Gurttrommel 34 (tools/build_mg34.py)
    reload                  #FPVmg42Reload.5DS (tools/build_mg34_reload.py)
    crouch                  w_mg42Crouch on the Lafette 42, with its shot (tools/build_mg34_lafette.py)
    ground                  w_mg42Stand and w_mg42Lie on the bipod, w_mg42MP on the anti-aircraft tripod (tools/build_mg34_ground.py)

--glb   holds MG42, Lafette42, Gurttrommel34 and Gurt34 (_textured.glb, _BaseColor / _ORM / _Normal .png)
--game  the unpacked game's models: the rigs, as for the MG 34
--out   gets Models/ and Maps/

The MG 34's scripts do the work; here is only what is different about this gun. The stationary guns keep the names of the game's
models, so that every mission has them, and with those the item (33), its limits and the gunner's poses.
"""
import os
import sys

import bpy

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_mg34 as b           # noqa: E402
import build_mg34_ground as g    # noqa: E402
import build_mg34_lafette as l   # noqa: E402
import build_mg34_reload as r    # noqa: E402

STAGES = 'fpv,world,picture,reload,crouch,ground'

# ---- the gun ----
b.SOURCE, b.MODEL = 'MG42', 'mg42'
b.SIGHT_LINE, b.FRONT_TIP = 0.1336, 0.1325
b.FPV_UP = 0.056 - b.SIGHT_LINE
b.MUZZLE, b.PORT = 0.839, (0.190, 0.045, 0.032)
b.BUTT = (-0.379, 0.040)
b.CORE, b.BARREL_SEEN, b.BORE_END = (0.473, 0.50), True, 0.0045
# The drum's mouth is over the feed tray's end, which is farther forward than the MG 34's feed and stands out farther. The drum is
# round: only with the tray's end inside it is there no light between the two when the reload shows this side.
b.DRUM_SHIFT = (0.031, -0.002, -0.004)
b.DRUM_CENTRE = tuple(p + q for p, q in zip(b.DRUM_CENTRE, b.DRUM_SHIFT))
b.FPV_KEEP = {'barrel_jacket': 0.75, 'bipod_head': 0.70, 'front_bushing': 0.70, 'muzzle_booster': 0.60, 'barrel': 0.5, 'grip_screws': 0.6,
              'buttstock': 0.35, 'stock_ferrule': 0.7}
b.FPV_TEXELS['trunnion'] = 0.8
b.WORLD_TURNED = {'muzzle_booster': 10, 'front_bushing': 10}
b.WORLD_HULLS = {'barrel_jacket': (70, (0.200, 0.0195, -0.0265), (0.744, 0.0860, 0.0265))}
b.WORLD_PARTS = {
    'receiver': (300, 0.0020), 'top_cover': (260, 0.0015), 'trunnion': (60, 0.0015), 'feed_tray': (90, 0.0012), 'barrel_latch': (50, 0.0012),
    'bipod_head': (60, 0.0012), 'bipod_leg_l': (80, 0.0012), 'bipod_leg_r': (80, 0.0012), 'buttstock': (150, 0.0025),
    'stock_ferrule': (40, 0.0015), 'cocking_handle': (60, 0.0012), 'front_sight': (24, 0.0006), 'front_sight_base': (30, 0.0008),
    'grip_panels': (80, 0.0012), 'grip_frame': (130, 0.0010), 'rear_sight': (90, 0.0008), 'rear_sight_base': (50, 0.0010),
    'trigger': (16, 0.0008),
}

# ---- the reload: the MG 34's, about this gun's drum ----
r.NAME = b.MODEL
r.DRUM = (r.DRUM[0] + b.DRUM_SHIFT[2], r.DRUM[1] + b.DRUM_SHIFT[1] + 0.1358 - b.SIGHT_LINE, r.DRUM[2] + b.DRUM_SHIFT[0])

# ---- on the Lafette 42 ----
FEED_X = 0.147                               # of the gun's source
l.MOUNT, l.ITEM = 'Lafette42', 33
l.LIMITS = 'up30,down35,left55,right55,matid12,hs240,vs240'
l.SHIFT = 0.040                              # with the grip's pin in the mount's rear hooks
l.RECOILS = ('front_gun_mount', 'rear_gun_mount', 'recoil_buffer', 'recoil_frame', 'trigger_linkage')
l.CRADLE = ('cradle', 'casing_chute', 'buffer_bracket')
l.FEED_Y = 0.081
l.CASES = (0.190, 0.088, 0.034)              # on the right, beside the feed: ahead of the cocking handle's tube
# The belt lies in the feed tray, which is wider than the MG 34's feed, and bends at its end.
l.WAY = ((0.050, 0.0), (0.024, 55.0), (0.034, 0.0), (0.0145, 35.0))
g.WAY = ((0.050, 0.0), (0.022, 90.0))
l.GUN_KEEP = {'barrel_jacket': 0.60, 'front_bushing': 0.45, 'muzzle_booster': 0.40, 'barrel': 0.4, 'grip_screws': 0.5, 'buttstock': 0.30,
              'stock_ferrule': 0.6, 'grip_panels': 0.5, 'cocking_handle': 0.7, 'bipod_head': 0.6, 'bipod_leg_l': 0.5, 'bipod_leg_r': 0.5,
              'receiver': 0.8, 'top_cover': 1.0, 'rear_sight': 1.0, 'front_sight': 1.0, 'feed_tray': 0.9, 'trunnion': 0.9}

# ---- on the bipod, and on the tripod ----
g.HINGE, g.SPREAD, g.LENGTH, g.SHORTER = (0.678, 0.002, 0.009), 28.0, 0.297, 0.0
g.KEEP = dict(l.GUN_KEEP, bipod_leg_l=0.7, bipod_leg_r=0.7)
# The clamp is about the jacket here, beside the lever of the barrel's change on its right.
g.CLAMP = 0.0384
g.PADS = (((0.256, -0.004, -0.0375), (0.292, 0.056, -0.0255)), ((0.256, -0.004, 0.0255), (0.292, 0.029, 0.0375)))
for gun in g.GUNS:
    if gun.model != 'MP':
        gun.hinge = g.HINGE[:2]


def folded(gun):
    """The bipod under the jacket, its feet back: on the Lafette it stays on this gun."""
    for n in g.LEGS:
        x = g.legs(gun[n], 5, -86)
        bpy.data.objects.remove(gun[n])
        x.name = n
        gun[n] = x


l.MADE_READY = [folded]


def main():
    a = b.parse_args(STAGES)
    for d in ('Models', 'Maps'):
        os.makedirs(os.path.join(a.out, d), exist_ok=True)
    stages = a.stage.split(',')
    if 'reload' in stages:
        r.build(a.game, a.out)
    for name, build in (('fpv', b.build_fpv), ('world', b.build_world), ('picture', b.build_picture)):
        if name in stages:
            build(a)
    if 'crouch' in stages:
        l.FEED_X = FEED_X + l.SHIFT
        l.build(a)
    if 'ground' in stages:
        l.FEED_X = FEED_X
        g.build(a)


if __name__ == '__main__':
    main()
