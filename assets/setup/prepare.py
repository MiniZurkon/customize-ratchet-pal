"""Prepare cosmetics from the player's own PAL extraction before gameplay."""
import hashlib
import json
import math
import os
import shutil
import sys
import tempfile
import traceback
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import courier
import parts
import wardrobe
import wrench_lights

REVISION = '2.0.0'
# The looks the plugin has the port draw (COURIER_LOOK, WRAITH_LOOK, SHADE_LOOK and CARBONOX_FACE in
# courier_armor.c): Ratchet's four secret skins give their places to them. The last is the Carbonox armor with
# his own head, for other headgear on it; the game's own Carbonox (6004) is left as it is.
COURIER_CLASS = '6008'
WRAITH_CLASS = '6007'
CARBONOX_FACE_CLASS = '6006'
SHADE_CLASS = '6005'
# Past OpenRAC's eight looks (more_looks.c), from the top of the numbers for looks: Model Swap Framework's
# imports take theirs from 6009 up.
WRAITH_BARE_CLASS = '7999'
SHADE_HOODED_CLASS = '7998'
FROST_CLASS = '7997'
FROST_HOODED_CLASS = '7996'
SANTA_CLASS = '7995'
# Under the Wraith Helmet, with its ears for his: the game's armors (0 to 4, from the top down) and the mod's own.
EARED_CLASSES = ('7994', '7993', '7992', '7991', '7990')
EARED_COURIER, EARED_SHADE, EARED_FROST, EARED_SANTA = '7989', '7988', '7987', '7986'
EARED_KNIGHT, KNIGHT_CLASS, KNIGHT_HOODED_CLASS = '7985', '7984', '7983'
# Under the Orrery, with no head at all: the game's armors (0 to 4) and the mod's own, in its order.
HEADLESS_CLASSES = ('7982', '7981', '7980', '7979', '7978')
HEADLESS_COURIER, HEADLESS_WRAITH, HEADLESS_SHADE, HEADLESS_FROST = '7977', '7976', '7975', '7974'
HEADLESS_SANTA, HEADLESS_KNIGHT, CLOCK_HOODED_CLASS = '7973', '7972', '7971'
CLOCK_CLASS, EARED_CLOCK = '7970', '7969'
FIT_OFFSETS = {'biker': (0, 0, 0.024), 'oxygen': (-0.012, 0, 0.046)}
MODELS = (0, 6004, 1290, 4831, 120640)

def textures(mesh, level, out, donor=None):
    for image in parts.Glb.read(mesh).doc.get('images', []):
        name = Path(image['uri']).name
        if image['uri'] != '../textures/' + name:
            raise ValueError('Unexpected texture path in ' + str(mesh))
        dest = out / 'textures' / name
        dest.parent.mkdir(exist_ok=True)
        source = level / 'textures' / name
        if donor and name in donor:
            source = donor[name]
        if not source.is_file() and name.startswith('metal_'):  # the chrome and glass maps are the same in every level
            source = level.parent / 'level_04' / 'textures' / name
        shutil.copyfile(source, dest)

def without_goggles(piece):
    # The PAL lens and rim form one welded island across the front of the shell.
    positions = [tuple(round(x, 3) for x in v) for v in piece['attrs']['POSITION'][0]]
    neighbors = {}
    for tri in piece['tris']:
        points = [positions[i] for i in tri]
        for point in points:
            neighbors.setdefault(point, set()).update(points)
    candidates = []
    while neighbors:
        pending = [next(iter(neighbors))]
        island = set()
        while pending:
            point = pending.pop()
            if point in island:
                continue
            island.add(point)
            pending.extend(neighbors.pop(point) - island)
        if (len(island) == 216 and min(p[0] for p in island) > 0
                and min(p[1] for p in island) < -8 and max(p[1] for p in island) > 8):
            candidates.append(island)
    if len(candidates) != 1:
        raise ValueError('Could not identify the PAL biker goggles')
    return dict(piece, tris=[t for t in piece['tris'] if positions[t[0]] not in candidates[0]])

def narrow_biker(piece):
    # PAL model coordinates: Y runs from ear to ear.
    width = 0.96
    attrs = dict(piece['attrs'])
    positions, *fmt = attrs['POSITION']
    attrs['POSITION'] = ([(x, y * width, z) for x, y, z in positions], *fmt)
    if 'NORMAL' in attrs:
        normals, *fmt = attrs['NORMAL']
        adjusted = []
        for x, y, z in normals:
            y /= width
            length = math.hypot(x, y, z) or 1
            adjusted.append((x / length, y / length, z / length))
        attrs['NORMAL'] = (adjusted, *fmt)
    return dict(piece, attrs=attrs)

def make_gear(barlow, out):
    classes = json.loads((barlow/'manifest.json').read_bytes())['classes']['moby']
    def model(number):
        entry = classes[str(number)]
        if entry['mesh'] != f'mobys/moby_{number}.glb':
            raise ValueError('Unexpected model path for ' + str(number))
        return parts.Glb.read(barlow / entry['mesh'])
    def head(g):
        return parts.split(g.prims(), parts.head_joints(g))[1]
    (out/'gear').mkdir()
    for name, number in [('face',0),('shell',6004),('commando',1290),('biker',4831),('oxygen',120640)]:
        g = model(number)
        scale = classes[str(number)]['scale']
        pieces = head(g) if number in (0,6004) else g.prims()
        pivot = g.bind_position(8) if number in (0,6004) else (0,0,0)
        mesh = out / 'gear' / (name + '.glb')
        fitted = [parts.scaled(parts.moved(p,*[-v for v in pivot]), (0,0,0), scale) for p in pieces]
        if name == 'biker':
            fitted = [narrow_biker(p) for p in fitted]
        if name in FIT_OFFSETS:
            fitted = [parts.moved(p, *FIT_OFFSETS[name]) for p in fitted]
        parts.write_prop(mesh, fitted, name)
        textures(mesh,barlow,out)
        shine = [dict(p, metal=False) for p in fitted if p['metal'] and number not in (0, 6004)]
        if shine:  # the chrome and glass laid over it, for the Wardrobe
            mesh = out / 'gear' / (name + '-shine.glb')
            parts.write_prop(mesh, shine, name + '-shine')
            textures(mesh,barlow,out)
        if name == 'biker':
            shell = without_goggles(next(p for p in pieces if not p['metal']))
            shell = parts.moved(parts.scaled(shell, (0,0,0), scale), *FIT_OFFSETS[name])
            parts.write_prop(out/'gear/biker-bare.glb', [narrow_biker(shell)], 'biker-bare')

# Most looks are the same in every level: they are made once, in assets/looks, and each level's folder has a link to them
# (OpenRAC wants every level's models in that level's folder). A disk without links gets copies.
SHARED = 'looks'


def link(source, dest):
    dest.parent.mkdir(exist_ok=True, parents=True)
    if dest.exists():
        return
    try:
        os.link(source, dest)
    except OSError:
        shutil.copyfile(source, dest)


def his(some, start='ratchet_', folder=None, donors=None):
    """Parts of another level's model, or another model, with their pictures under names of their own here."""
    for part in some:
        if part['uri'] and not Path(part['uri']).name.startswith((start, 'metal_')):
            name = Path(part['uri']).name
            donors[start + name] = folder/'textures'/name
            part['uri'] = '../textures/' + start + name
    return some


class Heads:
    """Ratchet as level_04 has him, and what goes on his neck: his own face, and the one under the Wraith Helmet."""

    def __init__(self, source_level):
        self.folder, self.donors = source_level, {n: courier.SOURCE/n for n in courier.SUIT_TEXTURES}
        self.ratchet = parts.Glb.read(source_level/'mobys/moby_0.glb')
        self.own, face = parts.split(self.ratchet.prims(), parts.head_joints(self.ratchet))
        self.face = self.his(face)
        self.dark, self.kept = courier.wraith_head(self.ratchet, parts.SCALE, self.face)

    def his(self, some, start='ratchet_'):
        return his(some, start, self.folder, self.donors)


def make_looks(source_level, out):
    """The looks that are Ratchet's own body in an undersuit of the mod's: the same in every level."""
    him = Heads(source_level)
    ratchet, face, eared = him.ratchet, him.face, him.dark + him.kept
    bare = courier.without_ears(ratchet, parts.SCALE, face)
    suit, tail = courier.undersuit(ratchet, parts.SCALE)
    him.his(tail)
    looks = {COURIER_CLASS: suit + tail + face, EARED_COURIER: suit + tail + eared, HEADLESS_COURIER: suit + tail}
    suit, head = courier.wraith(ratchet, parts.SCALE, face)
    looks[WRAITH_CLASS] = suit + head
    looks[WRAITH_BARE_CLASS] = courier.wraith_bare(ratchet, parts.SCALE) + face
    looks[HEADLESS_WRAITH] = courier.wraith_bare(ratchet, parts.SCALE)
    # Each with his own head, under its own hood or helm (None: it has none), under the Wraith Helmet and under the Orrery.
    for make, plain, hooded, under, none in (
            (courier.shade, SHADE_CLASS, SHADE_HOODED_CLASS, EARED_SHADE, HEADLESS_SHADE),
            (courier.frost, FROST_CLASS, FROST_HOODED_CLASS, EARED_FROST, HEADLESS_FROST),
            (courier.santa, SANTA_CLASS, None, EARED_SANTA, HEADLESS_SANTA),
            (courier.knight, KNIGHT_CLASS, KNIGHT_HOODED_CLASS, EARED_KNIGHT, HEADLESS_KNIGHT),
            (courier.clock, CLOCK_CLASS, None, EARED_CLOCK, CLOCK_HOODED_CLASS)):
        looks[plain] = make(ratchet, parts.SCALE) + face
        looks[under] = make(ratchet, parts.SCALE) + eared
        looks[none] = make(ratchet, parts.SCALE)
        if hooded:
            looks[hooded] = make(ratchet, parts.SCALE, True) + bare
    body = him.his(him.own)
    looks[EARED_CLASSES[0]] = body + eared
    looks[HEADLESS_CLASSES[0]] = body
    folder = out/SHARED/'mobys'
    folder.mkdir(parents=True)
    for number, look in looks.items():
        mesh = folder/f'moby_{number}.glb'
        parts.write_class(mesh, ratchet, look, 'moby_' + number)
        textures(mesh, source_level, out/SHARED, him.donors)


def make_body(level, out, assets, heads, made):
    """A level's looks: links to the shared ones, and those on the armors it has itself. `heads`: gives the Heads, made
    when first asked for; `made`: what this run has made so far, by what it was made of."""
    folder = out/'mobys'
    folder.mkdir()
    numbers = []
    for f in sorted((assets/SHARED/'mobys').glob('moby_*.glb')):
        link(f, folder/f.name)
        numbers.append(f.stem[5:])
    for f in (assets/SHARED/'textures').glob('*.png'):
        its = level/'textures'/f.name  # the game's chrome and glass: the level's, where it has them
        if f.name.startswith('metal_') and its.is_file():
            (out/'textures').mkdir(exist_ok=True)
            shutil.copyfile(its, out/'textures'/f.name)
        else:
            link(f, out/'textures'/f.name)
    source_level = level.parent/'level_04'

    def own(number, source, start, make):
        """A look on the level's own armor `source`: one made of the same file for another level will do."""
        mesh, key = folder/f'moby_{number}.glb', (number, start, hashlib.sha1(source.read_bytes()).digest())
        if key in made and made[key].is_file():
            link(made[key], mesh)
        else:
            parts.write_class(mesh, *make(source), 'moby_' + number)
            made[key] = assets/level.name/'mobys'/mesh.name
        textures(mesh, level, out, heads().donors)
        numbers.append(number)

    def carbonox(head):
        def make(source):
            g, him = parts.Glb.read(source), heads()
            if g.doc.get('animations'):
                raise ValueError('Unexpected animations in ' + str(level))
            body, helmet = parts.split(g.prims(), parts.head_joints(g))
            if not body or not helmet:
                raise ValueError('Could not split Carbonox at ' + str(level))
            if him.ratchet.skeleton_parents() != g.skeleton_parents() or any(
                    him.ratchet.bind_position(i) != g.bind_position(i) for i in parts.head_joints(him.ratchet)):
                raise ValueError('Incompatible Carbonox facial skeleton in ' + str(level))
            return (g, body + him.face) if head == 'face' else (him.ratchet, body + (
                him.dark + him.kept if head == 'dark' else []))
        return make

    own(CARBONOX_FACE_CLASS, level/'mobys/moby_6004.glb', '', carbonox('face'))
    own(EARED_CLASSES[4], level/'mobys/moby_6004.glb', '', carbonox('dark'))
    own(HEADLESS_CLASSES[4], level/'mobys/moby_6004.glb', '', carbonox('none'))
    for tier in (1, 2, 3):
        number = EARED_CLASSES[tier]
        at = next((l for l in (level, source_level) if (l/f'mobys/moby_600{tier}.glb').is_file()), None)
        if at and parts.Glb.read(at/f'mobys/moby_600{tier}.glb').skeleton_parents() == heads().ratchet.skeleton_parents():
            def topped(top, start='armor_' if at != level else ''):
                def make(source):
                    him, g = heads(), parts.Glb.read(source)
                    body, _ = parts.split(g.prims(), parts.head_joints(g))
                    return him.ratchet, (him.his(body, start) if start else body) + top(him)
                return make
            if at != level:  # their pictures' names, also when the look is a link
                him = heads()
                him.his([dict(p) for p in parts.Glb.read(at/f'mobys/moby_600{tier}.glb').prims()], 'armor_')
            for look, top in ((number, lambda him: him.dark + him.kept), (HEADLESS_CLASSES[tier], lambda him: [])):
                own(look, at/f'mobys/moby_600{tier}.glb', 'armor_' if at != level else '', topped(top))
        else:  # better the first suit than nobody at all
            for look, first in ((number, EARED_CLASSES[0]), (HEADLESS_CLASSES[tier], HEADLESS_CLASSES[0])):
                link(assets/SHARED/'mobys'/f'moby_{first}.glb', folder/f'moby_{look}.glb')
                numbers.append(look)
    (out/'classes.json').write_text(json.dumps({'moby': {
        n: {'mesh': f'mobys/moby_{n}.glb', 'scale': parts.SCALE} for n in numbers}}), encoding='utf-8')


def fingerprint(files, known=None):
    """Size and time of each. `known`: those looked at before, as the levels have most of theirs in common."""
    known = {} if known is None else known
    for f in files:
        if f not in known:
            stat = f.stat()
            known[f] = [stat.st_size, stat.st_mtime_ns]
    return {str(f): known[f] for f in files}

def generate(assets, root):
    barlow = root/'level_04'
    gear_inputs=[barlow/'manifest.json']+[barlow/f'mobys/moby_{n}.glb' for n in MODELS]
    groups=[('gear', gear_inputs, barlow, assets, make_gear)]
    # The Courier set is this mod's own models, fitted here to the player's Ratchet.
    courier_inputs = [courier.SOURCE/(n+e) for n in courier.PIECES for e in ('.glb','.png')]
    courier_inputs += [courier.SOURCE/(n+'.glb') for n in courier.PLATES]
    courier_inputs += [courier.SOURCE/(n+'.glb') for n in courier.EYEWEAR]
    courier_inputs += [courier.SOURCE/n for n in courier.PLATE_TEXTURES + ('courier-eyewear.png',)]
    courier_inputs += [barlow/'manifest.json', barlow/'mobys/moby_0.glb']
    groups.append(('courier', courier_inputs, barlow, assets, courier.make))
    wrench_files = [barlow/f'mobys/moby_{n}.glb' for n in (71,6021,6022)]
    if all(f.is_file() for f in wrench_files):
        def make_wrenches(level, out):
            (out/'wrenches').mkdir()
            for src in wrench_files:
                mesh = out/'wrenches'/src.name
                shutil.copyfile(src, mesh)
                textures(mesh, level, out)
                if src.stem in ('moby_6021', 'moby_6022'):
                    wrench_lights.bake(mesh)
        groups.append(('wrenches', wrench_files, barlow, assets, make_wrenches))
    # The Wardrobe's Ratchet, from all of the above (made before it: the order here is the order of work).
    def make_wardrobe(level, out):
        (out/'wardrobe').mkdir()
        wardrobe.make(level, out, assets/'gear', assets/'wrenches')
    looks = [barlow/f'mobys/moby_{n}.glb' for n in (2675,6001,6002,6003,6004)]
    groups.append(('wardrobe', [f for f in dict.fromkeys(gear_inputs + courier_inputs + wrench_files + looks
                                + sorted(courier.SOURCE.glob('*.glb')) + sorted(courier.SOURCE.glob('*.png'))
                                + [HERE/'wardrobe.py']) if f.is_file()], barlow, assets, make_wardrobe))
    skinned = [courier.SOURCE/(n+'.glb') for n in courier.WRAITH_SKINNED + courier.SHADE_SKINNED + courier.FROST_SKINNED
               + courier.SANTA_SKINNED + courier.KNIGHT_SKINNED + courier.CLOCK_SKINNED]
    pictures = [courier.SOURCE/n for n in courier.SUIT_TEXTURES]
    groups.append((SHARED, [barlow/'mobys/moby_0.glb'] + skinned + pictures, barlow, assets, make_looks))
    him, made = [], {}

    def heads():
        if not him:
            him.append(Heads(barlow))
        return him[0]

    for level in sorted(root.glob('level_[0-9][0-9]')):
        src=level/'mobys/moby_6004.glb'
        if not src.is_file(): continue
        armors = [f for l in (level, barlow) for f in (l/f'mobys/moby_600{t}.glb' for t in (1,2,3)) if f.is_file()]
        groups.append((level.name, [src, barlow/'mobys/moby_0.glb'] + armors + skinned + pictures, level, assets/level.name,
                       lambda level, out: make_body(level, out, assets, heads, made)))
    state_file=assets/'.customize-cache.json'
    try:
        state=json.loads(state_file.read_text('utf-8'))
    except (OSError,ValueError):
        state={}
    if state.get('revision') != REVISION: state={'revision':REVISION}
    def texture_inputs(level, names):
        return [courier.SOURCE/n if n in courier.SUIT_TEXTURES else
                barlow/'textures'/n[8:] if n.startswith('ratchet_') else barlow/'textures'/n[6:] if n.startswith('armor_') else
                level/'textures'/n if (level/'textures'/n).is_file() else barlow/'textures'/n for n in names]
    changed, known = 0, {}
    for key, sources, level, target, make in groups:
        if key.startswith('level_'):  # until 1.0.2 the mod had a Carbonox of its own here, in the game's place
            (target/'mobys/moby_6004.glb').unlink(missing_ok=True)
        cached=state.get(key,{})
        names=cached.get('textures',[])
        if any(Path(n).name!=n or not n.endswith('.png') for n in names): names=[]
        inputs=fingerprint(sources+texture_inputs(level, names), known)
        outputs=cached.get('outputs',{})
        if inputs==cached.get('inputs') and outputs and all((target/f).is_file()
                and (target/f).stat().st_size==size for f,size in outputs.items()):
            continue
        with tempfile.TemporaryDirectory(prefix='.prepare-',dir=assets) as tmp:
            out=Path(tmp)
            try:
                make(level,out)
            except Exception:
                if key not in ('courier', 'wardrobe'):
                    raise
                # The game's own cosmetics still work without the extra helmet.
                (assets/(key+'-error.txt')).write_text(traceback.format_exc(),encoding='utf-8')
                continue
            if key in ('courier', 'wardrobe'):
                (assets/(key+'-error.txt')).unlink(missing_ok=True)
            names=sorted(f.name for f in (out/'textures').glob('*.png'))
            outputs={}
            for f in sorted(out.rglob('*')):
                if f.is_file():
                    rel=f.relative_to(out)
                    dest=target/rel
                    dest.parent.mkdir(exist_ok=True,parents=True)
                    outputs[rel.as_posix()]=f.stat().st_size
                    if not (dest.exists() and os.path.samefile(f, dest)):  # else both are links to one file already
                        os.replace(f,dest)
        state[key]={'inputs':fingerprint(sources+texture_inputs(level, names), known),
                    'textures':names,'outputs':outputs}
        changed+=1
    if changed:
        pending=state_file.with_suffix('.tmp')
        pending.write_text(json.dumps(state),encoding='utf-8')
        os.replace(pending,state_file)
    return changed

def prepare(assets, root):
    # The OS releases this lock when a game exits, including a failed preparation.
    with (assets/'.prepare-lock').open('a+b') as lock:
        if os.name=='nt':
            import msvcrt
            if lock.tell()==0: lock.write(b'0');lock.flush()
            lock.seek(0)
            msvcrt.locking(lock.fileno(),msvcrt.LK_LOCK,1)
        else:
            import fcntl
            fcntl.flock(lock,fcntl.LOCK_EX)
        return generate(assets,root)

if __name__=='__main__':
    assets=HERE.parent
    data=assets.parent.parent.parent
    try:
        prepare(assets,data/'port/pal')
    except Exception:
        (assets/'setup-error.txt').write_text(traceback.format_exc(),encoding='utf-8')
        raise
    else:
        (assets/'setup-error.txt').unlink(missing_ok=True)
