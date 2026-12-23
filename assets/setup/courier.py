"""Fit the original Courier set (helmet, oxygen mask, eyewear, armor and boots) and the Wraith, Shade, Whiteout and Champion Armors and the Santa Suit to Ratchet's head from the player's own extraction.

All of it (assets/original) is original work: no game mesh, texture or data is in it. The helmet is in
its own units and the mask in the helmet's, its origin at the middle of the head, X to the front, Y ear to ear, Z up. `fit` finds
the uniform scale and the place at which the shell sits evenly around the skull."""
import json
import math
import shutil
import struct
from pathlib import Path

import parts

PIECES = ('courier', 'courier-mask')
# Eyewear, in the helmet's units like the mask, but drawn from joint 8 itself (courier_eyewear.c).
EYEWEAR = ('eye-goggles', 'eye-lens', 'eye-emitter', 'eye-shield')
# The armor's plates and the joint each one rides on, as courier_armor.c lists them.
ARMOR = {'chest': 5, 'belt': 2, 'hips': 1, 'shoulder-l': 73, 'shoulder-r': 53,
         'gauntlet-l': 75, 'gauntlet-r': 55, 'thigh-l': 98, 'thigh-r': 92,
         'shin-l': 99, 'shin-r': 93, 'boot-l': 100, 'boot-r': 94}
# The Wraith Armor, its helmet (joint 8) and the lights drawn over it with it.
WRAITH = {**ARMOR, 'helmet': 8, 'horns': 8, 'glow-core': 5, 'glow-visor': 8,
          'sockets': 8, 'cuffs': 8, 'glow-chest': 5,
          **{'ear-%s%d' % (_s, _n): _j + _n for _s, _j in (('l', 41), ('r', 44)) for _n in range(3)}}
# The pieces its beams of light run over, by set and place (BEAMS in courier_armor.c).
for _stem, _joints in {'l': (41, 41, 42, 42, 43, 43, 43, 43), 'r': (44, 44, 45, 45, 46, 46, 46, 46),
                       't': (104, 104, 105, 105, 105, 106, 106, 106, 107, 107, 109, 110, 110),
                       'v': (8,) * 8}.items():
    WRAITH.update({'beam-%s%02d' % (_stem, _place): _joint for _place, _joint in enumerate(_joints)})
# Its own ears and tail, skinned to his joints for them.
WRAITH_SKINNED = ('wraith-ear-l', 'wraith-ear-r', 'wraith-tail')
SHELL_TEXTURE = 'wraith-shell.png'
# The Shade Armor, its hood (joint 8), its scarf and its lights.
SHADE = {**ARMOR, 'mask': 8, 'hood': 8, 'cuffs': 8, 'scarf-neck': 5,
         **{'scarf%02d' % _n: 5 for _n in range(12)},
         'glow-chest': 5, 'glow-gauntlet-l': 75, 'glow-gauntlet-r': 55, 'glow-visor': 8,
         **{'beam-v%02d' % _n: 8 for _n in range(8)}}
SHADE_SKINNED = ('shade-tail', 'shade-wrap-l', 'shade-wrap-r')
SHADE_TEXTURES = ('shade-suit.png', 'shade-shell.png')
# The Whiteout Armor, its Furnace Helmet (joint 8), the lantern on his tail, its fires, and a puff of smoke.
FROST = {**ARMOR, 'collar': 5, 'furnace': 8, 'door': 8, 'chimney': 8, 'fire': 8, 'cuffs': 8, 'lantern': 110,
         'glow-flame0': 8, 'glow-flame1': 8, 'glow-eye-l': 8, 'glow-eye-r': 8, 'glow-stove': 5, 'glow-coil-l': 75, 'glow-coil-r': 55,
         'glow-lantern': 110, 'puff': None}
FROST_SKINNED = ('frost-tail', 'frost-wrap-l', 'frost-wrap-r')
FROST_TEXTURES = ('frost-suit.png', 'frost-shell.png')
# The Santa Suit with its string of lights and sack, the hat (its links swing: sway.c) and the beard.
SANTA = {**ARMOR, 'collar': 5, 'string': 1, 'sack': 5, 'tailbell': 110, 'hat': 8, **{'hat%d' % _n: 8 for _n in range(6)},
         'pompom': 8, 'beard': 8, 'beard-tip': 8, 'speck-l': 41, 'speck-r': 44, **{'glow-light%d' % _n: 1 for _n in range(3)}}
SANTA_SKINNED = ('santa-tail',)
SANTA_TEXTURES = ('santa-suit.png', 'santa-shell.png')
# The Champion Armor, its helm (joint 8), a band and a mace on his tail. Its cape and plume are nets of joints of their
# own, used as they are (cape.c).
KNIGHT = {**ARMOR, 'helm': 8, 'visor': 8, 'helmtrim': 8, 'cuffs': 8, 'tailband': 107, 'mace': 110}
KNIGHT_SKINNED = ('knight-tail', 'knight-wrap-l', 'knight-wrap-r')
KNIGHT_TEXTURES = ('knight-suit.png', 'knight-shell.png')
# The Clockwork Armor and the Orrery (joint 8), which he wears in place of a head. The wheels
# are meshes with a joint to each (clock.c), used as they are.
CLOCK = {**ARMOR, 'glow-window': 5, 'orrery': 8, 'glow-sun': 8, 'glow-eyes': 8, 'bob': 110}
# Those meshes, and the joint each is on.
CLOCK_WORKS = {'chest': 5, 'belt': 2, 'shoulder-l': 73, 'shoulder-r': 53, 'gauntlet-l': 75, 'gauntlet-r': 55,
               'shin-l': 99, 'shin-r': 93, 'orrery': 8}
# Its ears, a mesh to each with joints of its own (wings.c), and the roots of his that they are on.
CLOCK_EARS = {'clock-ear-l': 41, 'clock-ear-r': 44}
CLOCK_SKINNED = ('clock-tail',)
CLOCK_TEXTURES = ('clock-suit.png', 'clock-shell.png')
PLATES = {**{'armor-' + n: j for n, j in ARMOR.items()}, **{'wraith-' + n: j for n, j in WRAITH.items()},
          **{'shade-' + n: j for n, j in SHADE.items()}, **{'frost-' + n: j for n, j in FROST.items()},
          **{'santa-' + n: j for n, j in SANTA.items()}, **{'knight-' + n: j for n, j in KNIGHT.items()},
          **{'clock-' + n: j for n, j in CLOCK.items()}}
PLATE_TEXTURES = ('courier-armor.png', 'wraith-armor.png', 'wraith-shell.png', 'wraith-helmet.png', 'wraith-visor.png',
                  'wraith-glow.png', 'wraith-beam-ear.png', 'wraith-beam-tail.png', 'wraith-beam-visor.png',
                  'shade-armor.png', 'shade-mask.png', 'shade-hood.png', 'shade-cloth.png', 'shade-glow.png',
                  'shade-visor.png', 'shade-beam-visor.png', 'shade-shell.png',
                  'frost-armor.png', 'frost-mask.png', 'frost-fire.png', 'frost-flame0.png', 'frost-flame1.png',
                  'frost-glow.png', 'frost-eye.png',
                  'frost-shell.png', 'frost-puff.png', 'santa-armor.png', 'santa-lights.png',
                  'knight-armor.png', 'knight-helm.png', 'knight-shell.png',
                  'clock-armor.png', 'clock-glow.png')
SOURCE = Path(__file__).resolve().parent.parent / 'original'
EAR_ROOTS = (41, 44)
JAW_PIECE = 36  # the small piece hanging by his left jaw: it would stick out of the Wraith's helmet
# The mod draws equipment this far from joint 8 (helmet_offset in the plugin): the mesh is stored
# from there, as the game's own helmets are.
ATTACH = struct.unpack('<3f', bytes.fromhex('de2752bb73bc9f391e7238be'))
CLEARANCE = 0.11

# The helmet shell's radius by angle from the face (rows) and elevation (columns), in its own units.
ELEVATION = (-50, -36, -14, 12, 34, 56, 74, 90)
AROUND = (0, 45, 67, 90, 105, 127, 150, 180)
SHELL = ((1.25, 1.25, 1.20, 1.12, 1.27, 1.22, 1.18, 1.18),
         (1.25, 1.25, 1.20, 1.12, 1.27, 1.22, 1.18, 1.18),
         (1.30, 1.36, 1.28, 1.15, 1.26, 1.23, 1.19, 1.18),
         (1.42, 1.46, 1.30, 1.16, 1.22, 1.23, 1.19, 1.18),
         (1.42, 1.44, 1.30, 1.20, 1.24, 1.23, 1.20, 1.18),
         (1.24, 1.25, 1.18, 1.20, 1.25, 1.26, 1.21, 1.18),
         (1.22, 1.22, 1.12, 1.14, 1.27, 1.28, 1.21, 1.18),
         (1.22, 1.22, 1.10, 1.10, 1.21, 1.28, 1.22, 1.18))


def _place(table, x):
    x = min(max(x, table[0]), table[-1])
    for i in range(len(table) - 1):
        if x <= table[i + 1]:
            return i, (x - table[i]) / (table[i + 1] - table[i])


def shell_radius(around, elevation):
    i, u = _place(AROUND, around)
    j, v = _place(ELEVATION, elevation)
    row = lambda k: SHELL[k][j] * (1 - v) + SHELL[k][j + 1] * v
    return row(i) * (1 - u) + row(i + 1) * u


def _covered(around, elevation):
    """Where the shell lies on the skull: not the open face, the ear holes, or below the rim."""
    if elevation < -20 or (around < 72 and elevation < 36):
        return False
    return not (100 < around < 157 and -16 < elevation < 60)


def gaps(points, scale, x0, z0):
    """The room between skull and shell in each direction the shell covers, in helmet units."""
    out = {}
    for x, y, z in points:
        x, y, z = (x - x0) / scale, abs(y) / scale, (z - z0) / scale
        r = math.sqrt(x * x + y * y + z * z)
        if r < 0.5:
            continue
        around, elevation = math.degrees(math.atan2(y, x)), math.degrees(math.asin(z / r))
        if _covered(around, elevation):
            # Near the crown the angle around means little: one wide cell there.
            key = (0 if elevation > 78 else round(around / 12), round(elevation / 12))
            gap = shell_radius(around, elevation) - r
            if gap < out.get(key, 9):
                out[key] = gap
    return out


def _cost(points, scale, x0, z0):
    found = gaps(points, scale, x0, z0).values()
    if len(found) < 25:
        return 99.0
    total = 0.0
    for gap in found:
        e = gap - CLEARANCE
        e = abs(e) * (2.0 if e < 0 else 1.0)
        total += e * e if e < 0.12 else 0.12 * (2 * e - 0.12)
    return total / len(found)


def fit(points):
    """(scale, x, z) of the helmet for skull `points` (X front, Y ear to ear, Z up)."""
    size = max(abs(p[1]) for p in points)
    middle = [p for p in points if abs(p[1]) < 0.35 * size]
    top, back = max(p[2] for p in middle), min(p[0] for p in middle)
    best = None
    for k in (0.65, 0.75, 0.85, 0.95, 1.05):
        s = size * k
        now = (s, back + 1.0 * s, top - 1.1 * s)
        cost, step = _cost(points, *now), 0.12 * s
        while step > 0.0015 * s:
            better = False
            for d in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1),
                      (1, 1, -1), (-1, -1, 1), (1, 0, -1), (-1, 0, 1)):
                new = (now[0] + d[0] * step * 0.5, now[1] + d[1] * step, now[2] + d[2] * step)
                c = _cost(points, *new) if new[0] > 0 else 99.0
                if c < cost:
                    now, cost, better = new, c, True
            if not better:
                step *= 0.5
        if best is None or cost < best[0]:
            best = (cost, now)
    cost, now = best
    if cost > 0.02:
        raise ValueError('The Courier Helmet does not fit this head (%.3f)' % cost)
    return now


def skull_points(ratchet, scale):
    """Points on his head without the ears, from joint 8, in the game's units."""
    parents = ratchet.skeleton_parents()

    def under(joint, roots):
        while joint >= 0:
            if joint in roots:
                return True
            joint = parents[joint]
        return False

    pivot = ratchet.bind_position(parts.HEAD_JOINT)
    _, head = parts.split(ratchet.prims(), parts.head_joints(ratchet))
    out = []
    for p in head:
        if p['metal']:
            continue
        pos = [tuple((v[i] - pivot[i]) * scale for i in range(3)) for v in p['attrs']['POSITION'][0]]
        joints, weights = p['attrs']['JOINTS_0'][0], p['attrs']['WEIGHTS_0'][0]
        ear = [under(j[max(range(4), key=lambda k: w[k])], EAR_ROOTS) for j, w in zip(joints, weights)]
        for tri in p['tris']:
            if any(ear[v] for v in tri):
                continue
            a, b, c = (pos[v] for v in tri)
            out += [a, b, c, tuple(sum(q) / 3 for q in zip(a, b, c))]
            out += [tuple((m + n) / 2 for m, n in zip(*e)) for e in ((a, b), (b, c), (c, a))]
    return sorted(set(out))


# The undersuit: each part of his body and its place on courier-suit.png (256 by 256).
TAIL_FIRST = 104
LEGS = {**{j: -1 for j in range(92, 98)}, **{j: 1 for j in range(98, 104)}}
ARMS = {52, 53, 54, 72, 73, 74}
GLOVES = set(range(55, 72)) | set(range(75, 92))
FEET = {94, 95, 96, 97, 100, 101, 102, 103}
SUIT_TEXTURE = 'courier-suit.png'
WRAITH_SUIT_TEXTURE = 'wraith-suit.png'
SUIT_TEXTURES = (SUIT_TEXTURE, WRAITH_SUIT_TEXTURE, SHELL_TEXTURE) + SHADE_TEXTURES + FROST_TEXTURES + SANTA_TEXTURES + KNIGHT_TEXTURES \
                + CLOCK_TEXTURES


def _span(value, first, last, at, size):
    return (at + 1 + min(max((value - first) / (last - first), 0), 1) * (size - 2)) / 256


def _suit_uv(region, x, y, z):
    """Where a point of the bind pose (game units) falls on the suit's texture."""
    if region == 'torso':
        turn = abs(math.degrees(math.atan2(y, x + 0.02)))
        return _span(turn, 0, 180, 0, 128), _span(z, 0.96, 0.36, 0, 128)
    if region in ('leg-r', 'leg-l'):
        side = 1 if region == 'leg-l' else -1
        turn = abs(math.degrees(math.atan2(x + 0.035, side * y - 0.066)))
        return _span(turn, 0, 180, 128, 128), _span(z, 0.53, 0.05, 0, 128)
    turn = abs(math.degrees(math.atan2(x + 0.018, z - 0.885)))
    if region == 'arm':
        return _span(turn, 0, 180, 0, 128), _span(abs(y), 0.10, 0.40, 128, 64)
    return _span(turn, 0, 180, 128, 128), _span(abs(y), 0.32, 0.92, 128, 128)


def _region(joint):
    if joint >= TAIL_FIRST:
        return 'tail'
    if joint in LEGS:
        return 'leg-l' if LEGS[joint] > 0 else 'leg-r'
    return 'arm' if joint in ARMS else 'glove' if joint in GLOVES else 'torso'


def undersuit(ratchet, scale, texture=SUIT_TEXTURE):
    """His body below the head on the suit's own texture, his tail as it is, his feet left to the
    boots: (parts on the suit's texture, parts on the game's)."""
    body, _ = parts.split(ratchet.prims(), parts.head_joints(ratchet))
    body, _ = parts.split(body, FEET)
    suit, own = [], []
    for p in body:
        if p['metal']:
            continue
        joints, weights = p['attrs']['JOINTS_0'][0], p['attrs']['WEIGHTS_0'][0]
        top = [j[max(range(4), key=lambda k: w[k])] for j, w in zip(joints, weights)]
        regions = {}
        for tri in p['tris']:
            votes = [_region(top[v]) for v in tri]
            regions.setdefault(max(votes, key=votes.count), []).append(tri)
        for region, tris in regions.items():
            if region == 'tail':
                own.append(dict(p, tris=tris))
                continue
            uv = [_suit_uv(region, *(c * scale for c in v)) for v in p['attrs']['POSITION'][0]]
            suit.append(dict(p, tris=tris, uri='../textures/' + texture,
                             material={'doubleSided': True, 'pbrMetallicRoughness':
                                       {'metallicFactor': 0, 'roughnessFactor': 1}},
                             attrs=dict(p['attrs'], TEXCOORD_0=(uv, 5126, 'VEC2', False))))
    return suit, own


def wraith_head(ratchet, scale, face):
    """What is under the Wraith Helmet, on any body: the Wraith's own ears in place of his, on dark mounts; the back of
    his head is dark too, as the helmet's rim leaves it open: (parts of the mod's, parts of his face)."""
    suit, plain_material = [], {'doubleSided': True, 'pbrMetallicRoughness': {'metallicFactor': 0, 'roughnessFactor': 1}}
    parents, head, kept = ratchet.skeleton_parents(), ratchet.bind_position(parts.HEAD_JOINT), []
    centre = (head[0] + 0.03 / scale, 0.0, head[2] + 0.07 / scale)
    flat = 0.172 / scale
    for p in face:
        places, joints, weights = (list(p['attrs'][k][0]) for k in ('POSITION', 'JOINTS_0', 'WEIGHTS_0'))
        gone, dark = [], []
        for n, (v, j, w) in enumerate(zip(places, joints, weights)):
            root = joint = j[max(range(4), key=lambda k: w[k])]
            while root >= 0 and root not in EAR_ROOTS:
                root = parents[root]
            d = [a - b for a, b in zip(v, centre)]
            r = math.sqrt(sum(a * a for a in d)) or 1
            around, up = math.degrees(math.atan2(abs(d[1]), d[0])), math.degrees(math.asin(d[2] / r))
            # His ears and what stands out at their roots are pressed flat to his skull: the mounts.
            pressed = root >= 0 or (88 < around < 166 and -26 < up < 66 and r > flat)
            if pressed:
                k = min(1, flat / r)
                places[n] = tuple(c + a * k for c, a in zip(centre, d))
                joints[n], weights[n] = (parts.HEAD_JOINT, 0, 0, 0), (1.0, 0.0, 0.0, 0.0)
            gone.append(joint == JAW_PIECE)
            dark.append(pressed or d[0] * scale < -0.03)
        attrs = dict(p['attrs'])
        for key, values in (('POSITION', places), ('JOINTS_0', joints), ('WEIGHTS_0', weights)):
            attrs[key] = (values,) + tuple(attrs[key][1:])
        tris = [t for t in p['tris'] if not any(gone[v] for v in t)]
        plain = [t for t in tris if not any(dark[v] for v in t)]
        some = [t for t in tris if any(dark[v] for v in t)]
        if plain:
            kept.append(dict(p, attrs=attrs, tris=plain))
        if some and not p['metal']:
            suit.append(dict(p, tris=some, uri='../textures/' + WRAITH_SUIT_TEXTURE, material=plain_material,
                             attrs=dict(attrs, TEXCOORD_0=([(0.25, 0.9)] * len(joints), 5126, 'VEC2', False))))
    for name in WRAITH_SKINNED[:2]:
        suit += [dict(p, uri='../textures/' + p['uri']) for p in parts.Glb.read(SOURCE / (name + '.glb')).prims()]
    return suit, kept


def wraith(ratchet, scale, face):
    """The Wraith's look, under its helmet and without: its undersuit and tail, and that head: (the mod's, his face's)."""
    dark, kept = wraith_head(ratchet, scale, face)
    return wraith_bare(ratchet, scale) + dark, kept


def wraith_bare(ratchet, scale):
    """The Wraith's undersuit and tail, for his own head: under other headgear than its helmet, or none."""
    suit, _ = undersuit(ratchet, scale, WRAITH_SUIT_TEXTURE)
    for name in WRAITH_SKINNED[2:]:
        suit += [dict(p, uri='../textures/' + p['uri']) for p in parts.Glb.read(SOURCE / (name + '.glb')).prims()]
    return suit


def without_ears(ratchet, scale, face):
    """His face with the ears off, down to where a hood covers them."""
    parents, kept = ratchet.skeleton_parents(), []
    for p in face:
        off = []
        for v, j, w in zip(*(p['attrs'][k][0] for k in ('POSITION', 'JOINTS_0', 'WEIGHTS_0'))):
            root = j[max(range(4), key=lambda k: w[k])]
            while root >= 0 and root not in EAR_ROOTS:
                root = parents[root]
            off.append(root >= 0 and math.dist(v, ratchet.bind_position(root)) * scale > 0.12)
        tris = [t for t in p['tris'] if not any(off[v] for v in t)]
        if tris:
            kept.append(dict(p, tris=tris))
    return kept


def _hooded(ratchet, scale, texture, skinned, wraps):
    suit, _ = undersuit(ratchet, scale, texture)
    for name in skinned if wraps else skinned[:1]:
        suit += [dict(p, uri='../textures/' + p['uri']) for p in parts.Glb.read(SOURCE / (name + '.glb')).prims()]
    return suit


def shade(ratchet, scale, wraps=False):
    """The Shade's undersuit and its own tail; with `wraps`, for under its hood, the ones in place of his ears."""
    return _hooded(ratchet, scale, SHADE_TEXTURES[0], SHADE_SKINNED, wraps)


def frost(ratchet, scale, wraps=False):
    """The Whiteout's, the same way: `wraps` for under the Furnace Helmet."""
    return _hooded(ratchet, scale, FROST_TEXTURES[0], FROST_SKINNED, wraps)


def santa(ratchet, scale):
    return _hooded(ratchet, scale, SANTA_TEXTURES[0], SANTA_SKINNED, False)


def knight(ratchet, scale, wraps=False):
    """The Champion's, as the Shade's: `wraps` for under its helm."""
    return _hooded(ratchet, scale, KNIGHT_TEXTURES[0], KNIGHT_SKINNED, wraps)


def clock(ratchet, scale):
    return _hooded(ratchet, scale, CLOCK_TEXTURES[0], CLOCK_SKINNED, False)


def make(level, out):
    classes = json.loads((level / 'manifest.json').read_bytes())['classes']['moby']
    entry = classes['0']
    ratchet = parts.Glb.read(level / 'mobys/moby_0.glb')
    scale, x, z = fit(skull_points(ratchet, entry['scale']))
    place = (x - ATTACH[0], -ATTACH[1], z - ATTACH[2])
    (out / 'gear').mkdir()
    for name in PIECES:
        piece = parts.Glb.read(SOURCE / (name + '.glb')).prims()
        piece = [parts.moved(parts.scaled(p, (0, 0, 0), scale), *place) for p in piece]
        parts.write_prop(out / 'gear' / (name + '.glb'), piece, name)
        shutil.copyfile(SOURCE / (name + '.png'), out / 'gear' / (name + '.png'))
    for name in EYEWEAR:
        piece = parts.Glb.read(SOURCE / (name + '.glb')).prims()
        piece = [parts.moved(parts.scaled(p, (0, 0, 0), scale), x, 0, z) for p in piece]
        parts.write_prop(out / 'gear' / (name + '.glb'), piece, name)
    shutil.copyfile(SOURCE / 'courier-eyewear.png', out / 'gear/courier-eyewear.png')
    # The plates are made around his bind pose, in the game's units: each goes in its joint's frame.
    for name, joint in PLATES.items():
        pivot = ratchet.bind_position(joint) if joint is not None else (0, 0, 0)
        piece = parts.Glb.read(SOURCE / (name + '.glb')).prims()
        piece = [parts.moved(p, *[-c * entry['scale'] for c in pivot]) for p in piece]
        parts.write_prop(out / 'gear' / (name + '.glb'), piece, name)
    for name in PLATE_TEXTURES:
        shutil.copyfile(SOURCE / name, out / 'gear' / name)
