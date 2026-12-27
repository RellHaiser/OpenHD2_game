"""Checks a weapon's .4ds model against what the game looks for (docs/Weapon_Pipeline.md).

    python tools/weapon_check.py MODEL.4ds [MODEL.4ds ...] [--as world|fpv|seat]
                                 [--anim FILE.5ds ...] [--maps DIR ...] [--max-verts 30000]

The kind is guessed from the frames: "BARREL<seat>_<n>" makes a seat weapon (static gun, vehicle),
"fpv_weapon" a first-person model, anything else the model a soldier carries.
--anim lists the animation's tracks that find no frame, and the parts it cannot reach.
A static gun is also looked at from its cameraFPV, with the game's cut-off at 0.1 m.
--maps looks for the textures there. Exit code 1 when a model has an ERROR: something the game
drops, does not find or does not load. A WARN costs an effect, or breaks our own limits.
"""
import argparse
import fnmatch
import math
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hd2_4ds as h      # noqa: E402
import hd2_5ds as h5     # noqa: E402

VERTEX_CAP = 30000       # our own limit for a model's nearest level (the format's: 65,535 a mesh level)
VERTEX_TARGET = 18000    # what a pistol or submachine gun should stay below
ITEM_NAME_LENGTH = 19    # items.sav keeps the model names in 20 bytes
LYING_BOX = 0.31         # m, the highest static gun that a soldier can turn beside, lying (from the collision code of the game)
VIS, DUMMY = (h.FRAME_VISUAL,), (h.FRAME_DUMMY,)
KIND = {h.FRAME_VISUAL: 'a visual', h.FRAME_DUMMY: 'a dummy'}


def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]
def turned(v, axes): return [v[0] * axes[0][k] + v[1] * axes[1][k] + v[2] * axes[2][k] for k in range(3)]


class Checker:
    def __init__(self, path):
        self.path = path
        self.stem = os.path.splitext(os.path.basename(path))[0]
        self.model = h.load(path)
        self.frames = self.model['frames']
        self.found = []

    def error(self, text): self.found.append(('ERROR', text))
    def warn(self, text): self.found.append(('WARN', text))
    def info(self, text): self.found.append(('info', text))

    def below(self, root):
        """The frames below frame number `root` (1-based; 0: the whole model), as numbers."""
        inside = {root}
        for i, f in enumerate(self.frames, 1):       # a parent always comes earlier
            if f['parent'] in inside:
                inside.add(i)
        return sorted(inside - {root})

    def find(self, pattern, types, root=0):
        """The first frame of these types below `root`, any case, as FindChildFrame finds it."""
        for i in self.below(root):
            f = self.frames[i - 1]
            if f['type'] in types and fnmatch.fnmatchcase(f['name'].lower(), pattern.lower()):
                return i
        return 0

    def want(self, name, types, root, loss):
        """An effect's frame: missing or of the wrong type, `loss` is what does not work."""
        at = self.find(name, types, root)
        if not at:
            other = self.find(name, tuple(KIND), root)
            self.warn('"%s" is %s, not %s: %s' % (name, KIND[self.frames[other - 1]['type']], KIND[types[0]], loss)
                      if other else 'no "%s": %s' % (name, loss))
        return at

    # ---- what every model has to keep to ---------------------------------------------------

    def common(self, cap, maps):
        used = set()
        nearest = 0
        for f in self.frames:
            for n, lod in enumerate(f.get('lods') or []):
                count = len(lod['vertices']) // 32
                if n == 0:
                    nearest += count
                for g in lod['groups']:
                    used.add(g['material'])
                    if g['material'] > len(self.model['materials']):
                        self.error('"%s" uses material %d of %d' % (f['name'], g['material'],
                                                                   len(self.model['materials'])))
                    top = max(memoryview(g['faces']).cast('H'), default=-1)
                    if top >= count:
                        self.error('"%s" level %d: a face uses vertex %d of %d' % (f['name'], n, top, count))
            levels = f.get('lods') or []
            if len(levels) > 10:
                self.error('"%s" has %d levels, the engine loads 10' % (f['name'], len(levels)))
            steps = [lod['distance'] for lod in levels[:-1]]
            if any(d <= 0 for d in steps) or steps != sorted(steps):
                self.warn('"%s": the levels\' distances do not grow' % f['name'])
        text = '%d vertices in the nearest level' % nearest
        if nearest > cap:
            self.warn(text + ', over the cap of %d' % cap)
        elif nearest > VERTEX_TARGET:
            self.info(text + ', over the target of %d for a pistol or submachine gun' % VERTEX_TARGET)
        else:
            self.info(text)
        if 0 in used:
            self.warn('faces without a material')
        files = {os.path.basename(p).lower() for d in maps for p in os.listdir(d)}
        for n in sorted(used - {0}):
            if n > len(self.model['materials']):
                continue
            mat = self.model['materials'][n - 1]
            if not mat['diffuse_map']:
                self.warn('material %d has no texture' % n)
            for name in (mat['diffuse_map'], mat.get('alpha_map'), mat.get('env')):
                if name and re.search(r'[\\/]', name):
                    self.error('texture "%s": the name has a folder' % name)
                elif name and maps and name.lower() not in files:
                    self.warn('texture "%s" is not in --maps' % name)

    def item_name(self):
        if len(self.stem) > ITEM_NAME_LENGTH:
            self.error('"%s" is longer than the %d characters items.sav keeps' % (self.stem, ITEM_NAME_LENGTH))

    # ---- the three kinds -------------------------------------------------------------------

    def world(self):
        self.item_name()
        root = self.find(self.stem, VIS)
        if not root:
            self.error('no visual named "%s", as the file: the item has no model' % self.stem)
            return
        self.want('shdum', DUMMY, root, 'shots have no muzzle to start from')
        self.want('blsdum', DUMMY, root, 'no muzzle blast')
        self.want('cardum', DUMMY, root, 'no cartridge cases')
        self.want('flash', VIS, root, 'no muzzle flash')
        self.want('RW', DUMMY, root, 'no grip for the right hand')
        self.want('LW', DUMMY, root, 'no grip for the left hand')
        self.want('backlink', DUMMY, root, 'not shown on the back')
        magazine = next((n for n in ('projectile', 'mag1', 'mag2', 'mag3') if self.find(n, VIS + DUMMY, root)), None)
        self.info('magazine or projectile: %s' % (magazine or 'none'))

    def fpv(self):
        self.item_name()
        weapon = self.find('fpv_weapon', VIS)
        if not weapon:
            self.error('no visual named "fpv_weapon": nothing is drawn in first person')
            return
        magazine = self.find('magazine', VIS + DUMMY)
        if magazine and magazine in self.below(weapon):
            self.warn('"magazine" is below "fpv_weapon"; the game expects it beside it')
        self.want('flash', VIS, weapon, 'no muzzle flash')
        self.want('blsdum', DUMMY, weapon, 'no muzzle blast')
        self.want('cardum', DUMMY, weapon, 'no cartridge cases')
        if any(len(f.get('lods') or []) > 1 for f in self.frames):
            self.info('has levels of detail; the first-person view needs one')

    def seat(self):
        seats = sorted({m.group(1) for f in self.frames if f['type'] == h.FRAME_VISUAL
                        for m in [re.match(r'BARREL(\d\d)_\d\d', f['name'], re.I)] if m})
        for seat in seats:
            for name in ('HORT', 'VERT'):
                if not self.find(name + seat + '*', DUMMY):
                    self.error('seat %s: no dummy "%s%s": the gun does not work' % (seat, name, seat))
            muzzles = n = 0
            while True:
                barrel = self.find('BARREL%s_%02d*' % (seat, n), VIS)
                if not barrel:
                    break
                f = self.frames[barrel - 1]
                if n == 0:
                    if not re.search(r'itemid\d+', f['params']):
                        self.error('"%s" has no "itemid" in its properties: the gun does not work' % f['name'])
                    for key in ('up', 'down', 'left', 'right', 'hs', 'vs'):
                        if not re.search(r'(^|[,\s])%s\d' % key, f['params']):
                            self.info('"%s" has no "%s": the game\'s default' % (f['name'], key))
                if self.find('SHDUM*', DUMMY, barrel):
                    muzzles += 1
                else:
                    self.warn('"%s" has no dummy "SHDUM": the game leaves the barrel out' % f['name'])
                n += 1
            if n and not muzzles:
                self.error('seat %s: no barrel is left: the gun does not work' % seat)
            if not n:
                self.error('seat %s: the barrels do not start at BARREL%s_00' % (seat, seat))
            if not self.find('VIEW' + seat + '*', VIS):
                self.info('seat %s: no visual "VIEW%s" (gunsight)' % (seat, seat))
        if not any(re.match(r'SEAT\d', f['name'] + f['params'], re.I) for f in self.frames):
            self.warn('no "SEAT" frame: nobody can man it')
        self.box()
        if len(seats) == 1:                              # (a vehicle's gunner sees much more than the gun)
            for f in self.frames:
                if f['type'] == h.FRAME_DUMMY and f['name'].lower().startswith('camerafpv'):
                    self.cut_open(f['name'])

    def places(self):
        """Of each frame: its axes and its position in the model."""
        place = []
        for f in self.frames:
            axes, pos = h5.quat_matrix(f['rot']), f['pos']
            if f['parent']:
                above, base = place[f['parent'] - 1]
                axes, pos = [turned(a, above) for a in axes], [a + b for a, b in zip(turned(pos, above), base)]
            place.append((axes, pos))
        return place

    def box(self):
        """The game keeps soldiers out of one box about a static gun's meshes. They get stuck under one that ends above the ground, and a soldier who
        lies can turn beside a low one only."""
        heights = [turned([a * b for a, b in zip(v, f['scale'])], axes)[1] + pos[1]
                   for f, (axes, pos) in zip(self.frames, self.places())
                   if f['type'] == h.FRAME_VISUAL and f.get('lods') and not f['rflags'] & h.VISUAL_NOT_IN_BOX
                   for v in struct.iter_unpack('<3f20x', f['lods'][0]['vertices'])] or [0.0]
        if min(heights) > 0.1:
            self.warn('nothing of it is lower than %.2f m above its origin: a soldier who leaves the gun gets stuck under it' % min(heights))
        if LYING_BOX < max(heights) < 0.6:               # (higher ones are not for lying soldiers)
            self.warn('%.2f m high: a soldier who lies beside it cannot turn (at most %.2f; visual flag 0x1000 takes a mesh out of the box)'
                      % (max(heights), LYING_BOX))

    def cut_open(self, camera):
        """Whether the seat's camera sees into a part: the game draws nothing nearer than 0.1 m, and no back faces."""
        near, columns, rows = 0.1, 64, 48
        half_width = math.tan(math.radians(40))          # 80 degrees on a 4:3 picture
        half_height = half_width * 0.75
        place = self.places()
        look, eye = place[next(i for i, f in enumerate(self.frames) if f['name'] == camera)]
        # What each ray meets first beyond the cut: its nearest front and its nearest back.
        front, back = {}, {}
        for f, (axes, pos) in zip(self.frames, place):
            if f['type'] != h.FRAME_VISUAL or not f.get('lods') or f['name'].upper().startswith('VIEW'):
                continue
            level = f['lods'][0]
            seen = []
            for v in struct.iter_unpack('<3f20x', level['vertices']):
                p = turned([a * b for a, b in zip(v, f['scale'])], axes)
                p = [a + b - c for a, b, c in zip(p, pos, eye)]
                seen.append([sum(a * b for a, b in zip(p, axis)) for axis in look])
            for g in level['groups']:
                for corners in struct.iter_unpack('<3H', g['faces']):
                    a, b, c = (seen[n] for n in corners)
                    if max(a[2], b[2], c[2]) <= near:
                        continue
                    x0, x1, y0, y1 = 0, columns, 0, rows
                    if min(a[2], b[2], c[2]) > near:     # else it may be anywhere in the picture
                        xs = [(p[0] / p[2] / half_width + 1) * columns / 2 for p in (a, b, c)]
                        ys = [(p[1] / p[2] / half_height + 1) * rows / 2 for p in (a, b, c)]
                        x0, x1 = max(0, math.floor(min(xs))), min(columns, math.ceil(max(xs)))
                        y0, y1 = max(0, math.floor(min(ys))), min(rows, math.ceil(max(ys)))
                    if x0 >= x1 or y0 >= y1:
                        continue
                    # Outside an edge when the ray passes the plane through it and the eye.
                    sides = cross(a, b), cross(b, c), cross(c, a)
                    n = cross([q - p for p, q in zip(a, b)], [q - p for p, q in zip(a, c)])
                    distance = dot(n, a)
                    for y in range(y0, y1):
                        for x in range(x0, x1):
                            ray = (((x + 0.5) * 2 / columns - 1) * half_width, ((y + 0.5) * 2 / rows - 1) * half_height, 1.0)
                            s = [dot(side, ray) for side in sides]
                            facing = dot(n, ray)
                            if not facing or not (min(s) >= 0 or max(s) <= 0):
                                continue
                            depth = distance / facing
                            if depth > near:
                                hits = front if facing < 0 else back
                                hits[x, y] = min(depth, hits.get((x, y), depth))
        inside = sum(depth < front.get(ray, 1e9) - 0.001 for ray, depth in back.items())
        if inside > columns * rows * 0.004:
            self.warn('"%s" sees into the model over %.1f %% of the picture: what is nearer than 0.1 m is cut away'
                      % (camera, 100.0 * inside / (columns * rows)))

    # ---- animations ------------------------------------------------------------------------

    def animation(self, path, kind):
        anim = h5.load(path)
        tracks = [o['name'] for o in anim['objects']]
        if kind == 'fpv':
            weapon = self.find('fpv_weapon', VIS)
            # Only the weapon, its own children and the magazine join the animated model.
            bound = {f['name'] for i, f in enumerate(self.frames, 1)
                     if i == weapon or f['parent'] == weapon or f['name'].lower() == 'magazine'}
        else:
            bound = {f['name'] for f in self.frames}
        name = os.path.basename(path)
        lost = [t for t in tracks if t not in bound and t != 'a' and not t.startswith('Bip01')]
        effects = ('flash', 'shdum', 'blsdum', 'cardum')     # the game finds these in any case
        own = [t for t in lost if t in effects and any(b.lower() == t for b in bound)]
        if own:
            self.info('%s: %s stay where the model has them (other capitals)' % (os.path.basename(path), ', '.join(own)))
        for t in lost:
            if t in own:
                continue
            same = [b for b in bound if b.lower() == t.lower()]
            deep = [f['name'] for f in self.frames if f['name'] == t]
            self.warn('%s: track "%s" %s' % (name, t, 'differs from "%s" in case only' % same[0] if same else
                                            'moves a frame that is not a direct child of "fpv_weapon"' if deep else
                                            'finds no frame'))
        self.keys(anim, name, kind)
        self.info('%s: %d frames (%.2f s), moves %s' % (name, anim['frames'], anim['frames'] / 25.0,
                                                      ', '.join(t for t in tracks if t in bound) or 'nothing here'))


    def keys(self, anim, name, kind):
        """Values no weapon has: they put a part, or the camera, out of sight."""
        rest = {f['name'].lower(): f['pos'] for f in self.frames}
        for o in anim['objects']:
            for track, (times, _) in h5.tracks(anim, o).items():
                up = [t for i, t in enumerate(times) if all(t > u for u in times[:i])]
                values = [h5.key(anim, o['name'], track, t) for t in up]
                size = [sum(x * x for x in v) ** 0.5 for v in values]
                if track == 'rot' and not all(0.98 < x < 1.02 for x in size):
                    self.error('%s: %s has a rotation that is none' % (name, o['name']))
                elif track == 'rot' and kind == 'seat' and o['name'].lower().startswith('camerafpv'):
                    tilt = max(math.degrees(2 * math.acos(min(1.0, abs(v[3]) / x))) for v, x in zip(values, size))
                    if tilt > 0.75:                      # (a stock gun has a crosshair, not sights to look over)
                        self.info('%s: %s turns by up to %.1f degrees: the gun\'s own sights would leave the middle of '
                                  'the picture during a shot' % (name, o['name'], tilt))
                if track == 'pos' and not all(x < 20 for x in size):
                    self.error('%s: %s goes %.3g m away' % (name, o['name'], max(size)))
                elif track == 'pos' and kind == 'seat' and o['name'].lower() in rest:
                    off = sum((x - y) ** 2 for x, y in zip(values[0], rest[o['name'].lower()])) ** 0.5
                    if off > 0.02:
                        self.warn('%s: %s starts %.0f mm from its place in the model' % (name, o['name'], off * 1000))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('models', nargs='+')
    ap.add_argument('--as', dest='kind', choices=('world', 'fpv', 'seat'))
    ap.add_argument('--anim', nargs='+', default=[])
    ap.add_argument('--maps', nargs='+', default=[])
    ap.add_argument('--max-verts', type=int, default=VERTEX_CAP)
    ap.add_argument('-q', '--quiet', action='store_true', help='only errors and warnings')
    a = ap.parse_args()
    failed = False
    for path in a.models:
        c = Checker(path)
        kind = a.kind or ('seat' if c.find('BARREL??_??*', VIS) else 'fpv' if c.find('fpv_weapon', VIS) else 'world')
        c.common(a.max_verts, a.maps)
        getattr(c, kind)()
        for anim in a.anim:
            c.animation(anim, kind)
        errors = sum(level == 'ERROR' for level, _ in c.found)
        failed |= errors > 0
        print('%s (%s): %s' % (os.path.basename(path), kind, '%d error(s)' % errors if errors else 'ok'))
        for level, text in c.found:
            if level != 'info' or not a.quiet:
                print('  %-5s %s' % (level, text))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
