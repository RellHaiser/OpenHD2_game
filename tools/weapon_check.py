"""Checks a weapon's .4ds model against what the game looks for (docs/Weapon_Pipeline.md).

    python tools/weapon_check.py MODEL.4ds [MODEL.4ds ...] [--as world|fpv|seat]
                                 [--anim FILE.5ds ...] [--maps DIR ...] [--max-verts 22000]

The kind is guessed from the frames: "BARREL<seat>_<n>" makes a seat weapon (static gun, vehicle),
"fpv_weapon" a first-person model, anything else the model a soldier carries.
--anim lists the animation's tracks that find no frame, and the parts it cannot reach.
--maps looks for the textures there. Exit code 1 when a model has an ERROR: something the game
drops, does not find or does not load. A WARN costs an effect, or breaks our own limits.
"""
import argparse
import fnmatch
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hd2_4ds as h      # noqa: E402
import hd2_5ds as h5     # noqa: E402

VERTEX_CAP = 22000       # our own limit for a model's nearest level (the format's: 65,535 a mesh level)
VERTEX_TARGET = 18000    # what a rifle or submachine gun should stay below
ITEM_NAME_LENGTH = 19    # items.sav keeps the model names in 20 bytes
VIS, DUMMY = (h.FRAME_VISUAL,), (h.FRAME_DUMMY,)
KIND = {h.FRAME_VISUAL: 'a visual', h.FRAME_DUMMY: 'a dummy'}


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
            self.warn(text + ', over the target of %d for a rifle or submachine gun' % VERTEX_TARGET)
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
        self.info('%s: %d frames (%.2f s), moves %s' % (name, anim['frames'], anim['frames'] / 25.0,
                                                      ', '.join(t for t in tracks if t in bound) or 'nothing here'))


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
