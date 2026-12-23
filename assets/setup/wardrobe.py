"""The Wardrobe's Ratchet: each body, helmet, mask and wrench of the menu, posed once from the player's own extraction and
this mod's models, and packed into one file its screen reads (csrc/figure.c). Nothing of it is in the mod itself.

wardrobe.bin, little endian: "WRD2", counts of pictures, meshes and pieces; a picture: width, height, offset of its RGBA;
a mesh: a name of 24 bytes, its first piece and how many; a piece: picture, flags, vertices, triangles and their offsets.
A vertex is eight floats (place, normal, u, v); a triangle three u16."""
import json
import math
import struct
import zlib
from pathlib import Path

import courier
import parts

# A piece's flags: light added to what is behind it; the game's chrome and glass, laid over it; seen from both sides; with
# places that are part clear.
ADDED, METAL, BOTH, CLEAR = 1, 2, 4, 8
HEAD = 0.9                     # how large the game draws his head
BOOTS = ((93, 94, 95, 96, 97), (99, 100, 101, 102, 103))  # his joints for each of the regular boot's five
SIDE = 256                     # the largest side a picture is kept at
SETS = {'courier': 'armor-', 'wraith': 'wraith-', 'shade': 'shade-', 'frost': 'frost-', 'santa': 'santa-', 'knight': 'knight-',
        'clock': 'clock-'}
HEAD_PIECES = ('helmet', 'horns', 'sockets', 'cuffs', 'glow-visor', 'mask', 'hood', 'furnace', 'door', 'chimney', 'fire',
               'glow-flame0', 'glow-flame1', 'glow-eye-l', 'glow-eye-r', 'helm', 'visor', 'helmtrim', 'orrery',
               'glow-sun', 'glow-eyes')


def turn(axis, degrees):
    a = math.radians(degrees) / 2
    q = [math.cos(a), 0, 0, 0]
    q[1 + axis] = math.sin(a)
    return q


def times(a, b):
    return [a[0]*b[0] - a[1]*b[1] - a[2]*b[2] - a[3]*b[3], a[0]*b[1] + a[1]*b[0] + a[2]*b[3] - a[3]*b[2],
            a[0]*b[2] - a[1]*b[3] + a[2]*b[0] + a[3]*b[1], a[0]*b[3] + a[1]*b[2] - a[2]*b[1] + a[3]*b[0]]


def rows(q):
    w, x, y, z = q
    return [[1 - 2*(y*y + z*z), 2*(x*y - w*z), 2*(x*z + w*y)], [2*(x*y + w*z), 1 - 2*(x*x + z*z), 2*(y*z - w*x)],
            [2*(x*z - w*y), 2*(y*z + w*x), 1 - 2*(x*x + y*y)]]


X, Y, Z = 0, 1, 2
# How he stands: his arms down, the wrench in his right hand, his fingers round it.
STAND = {5: turn(Y, 4), 8: turn(Y, 2), 73: turn(X, -62), 53: turn(X, 60), 74: times(turn(Z, -24), turn(X, -8)),
         54: times(turn(Z, 34), turn(X, 10)), 41: turn(X, -6), 44: turn(X, 6)}
for _joint in (57, 60, 63, 66):
    STAND[_joint] = turn(X, 52)
    STAND[_joint + 1] = turn(X, 60)
    STAND[_joint + 2] = turn(X, 40)
for _joint in (77, 80, 83, 86):
    STAND[_joint] = turn(X, -14)
    STAND[_joint + 1] = turn(X, -18)
    STAND[_joint + 2] = turn(X, -14)


class Pose:
    """Where each joint is: three rows of a turn and a place."""

    def __init__(self, ratchet, scale):
        parents = ratchet.skeleton_parents()
        self.head = {8}
        for j, p in enumerate(parents):
            if p in self.head:
                self.head.add(j)
        self.bind = [[c * scale for c in ratchet.bind_position(j)] for j in range(len(parents))]
        self.turn, self.place = [None] * len(parents), [None] * len(parents)
        for j, p in enumerate(parents):
            own = rows(STAND.get(j, [1, 0, 0, 0]))
            if p < 0:
                self.turn[j], self.place[j] = own, self.bind[j]
                continue
            step = [self.bind[j][k] - self.bind[p][k] for k in range(3)]
            up = self.turn[p]
            self.turn[j] = [[sum(up[r][i] * own[i][c] for i in range(3)) for c in range(3)] for r in range(3)]
            self.place[j] = [sum(up[r][i] * step[i] for i in range(3)) + self.place[p][r] for r in range(3)]

        # The game's animations draw his head smaller than his mesh has it; what is fixed to it keeps its size.
        root = self.place[8]
        for j in self.head:
            self.place[j] = [r + (a - r) * HEAD for a, r in zip(self.place[j], root)]

    def on(self, joint, v, n, own=False):
        """A place and a normal given in the joint's own frame. `own`: of his body, or sized to it."""
        t, p = self.turn[joint], self.place[joint]
        if own and joint in self.head:
            v = [c * HEAD for c in v]
        return ([t[r][0]*v[0] + t[r][1]*v[1] + t[r][2]*v[2] + p[r] for r in range(3)],
                [t[r][0]*n[0] + t[r][1]*n[1] + t[r][2]*n[2] for r in range(3)])


def picture(path):
    """A PNG of 8 bits as (width, height, RGBA), halved until it fits SIDE."""
    raw = path.read_bytes()
    if raw[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError('not a PNG: ' + path.name)
    at, data, palette, clear = 8, b'', b'', b''
    while at < len(raw):
        size, kind = struct.unpack('>I4s', raw[at:at + 8])
        body = raw[at + 8:at + 8 + size]
        if kind == b'IHDR':
            width, height, depth, colour, _, _, laced = struct.unpack('>IIBBBBB', body)
        elif kind == b'PLTE':
            palette = body
        elif kind == b'tRNS':
            clear = body
        elif kind == b'IDAT':
            data += body
        at += 12 + size
    if laced or depth not in (1, 2, 4, 8) or (depth != 8 and colour != 3 and colour != 0):
        raise ValueError('unexpected PNG: ' + path.name)
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[colour]
    wide = (width * channels * depth + 7) // 8
    data = zlib.decompress(data)
    lines, last = [], bytearray(wide)
    for y in range(height):
        kind = data[y * (wide + 1)]
        line = bytearray(data[y * (wide + 1) + 1:(y + 1) * (wide + 1)])
        if kind == 1:
            for i in range(channels, wide):
                line[i] = (line[i] + line[i - channels]) & 255
        elif kind == 2:
            line = bytearray((a + b) & 255 for a, b in zip(line, last))
        elif kind == 3:
            for i in range(wide):
                line[i] = (line[i] + (((line[i - channels] if i >= channels else 0) + last[i]) >> 1)) & 255
        elif kind == 4:
            for i in range(wide):
                a = line[i - channels] if i >= channels else 0
                b, c = last[i], last[i - channels] if i >= channels else 0
                p = a + b - c
                da, db, dc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if da <= db and da <= dc else b if db <= dc else c)) & 255
        lines.append(line)
        last = line
    out = bytearray(width * height * 4)
    if depth != 8:
        per, mask = 8 // depth, (1 << depth) - 1
        lines = [bytearray((line[x // per] >> (8 - depth * (x % per + 1))) & mask for x in range(width)) for line in lines]
        if colour == 0:
            lines = [bytearray(v * 255 // mask for v in line) for line in lines]
    flat = b''.join(bytes(line) for line in lines)
    if colour == 3:
        for k in range(3):
            table = bytes(palette[3 * i + k] if 3 * i + k < len(palette) else 0 for i in range(256))
            out[k::4] = flat.translate(table)
        out[3::4] = flat.translate(bytes(clear[i] if i < len(clear) else 255 for i in range(256)))
    elif colour in (0, 4):
        for k in range(3):
            out[k::4] = flat[::channels]
        out[3::4] = flat[1::2] if colour == 4 else b'\xff' * (width * height)
    else:
        for k in range(3):
            out[k::4] = flat[k::channels]
        out[3::4] = flat[3::4] if colour == 6 else b'\xff' * (width * height)
    while max(width, height) > SIDE and width % 2 == 0 and height % 2 == 0:
        half = bytearray(width * height)
        for k in range(4):
            p = out[k::4]
            rows_ = [p[y * width:(y + 1) * width] for y in range(height)]
            q = bytearray()
            for y in range(0, height, 2):
                a, b = rows_[y], rows_[y + 1]
                q += bytes((i + j + m + n) >> 2 for i, j, m, n in zip(a[::2], a[1::2], b[::2], b[1::2]))
            half[k::4] = q
        out, width, height = half, width // 2, height // 2
    return width, height, bytes(out)


class Pack:
    def __init__(self):
        self.pictures, self.names, self.meshes, self.pieces, self.blob = [], {}, [], [], bytearray()
        self.clear = set()

    def keep(self, data):
        self.blob += bytes(-len(self.blob) % 16)
        at = len(self.blob)
        self.blob += data
        return at

    def picture(self, path):
        key = str(path)
        if key not in self.names:
            w, h, rgba = picture(path)
            self.names[key] = len(self.pictures)
            self.pictures.append((w, h, self.keep(rgba)))
            alpha = rgba[3::4]
            if 50 * len(alpha.translate(None, bytes(range(9)) + bytes(range(230, 256)))) > len(alpha):
                self.clear.add(self.names[key])
        return self.names[key]

    def mesh(self, name, prims):
        """`prims`: (places, normals, uvs, triangles, picture's path or None, flags)."""
        first = len(self.pieces)
        for places, normals, uvs, tris, path, flags in prims:
            tris = [t for t in tris if len(set(t)) == 3]
            for start in range(0, len(tris), 20000):  # at most 65536 vertices a piece
                some = tris[start:start + 20000]
                used = sorted({v for t in some for v in t})
                where = {v: k for k, v in enumerate(used)}
                vertices = b''.join(struct.pack('<8f', *places[v], *normals[v], *uvs[v]) for v in used)
                faces = b''.join(struct.pack('<3H', *[where[v] for v in t]) for t in some)
                on = self.picture(path) if path else -1
                part = CLEAR if on in self.clear and not flags & (ADDED | METAL) else 0
                self.pieces.append((on, flags | part, len(used), len(some),
                                    self.keep(vertices), self.keep(faces)))
        self.meshes.append((name, first, len(self.pieces) - first))

    def write(self, path):
        head = 16 + 12 * len(self.pictures) + 32 * len(self.meshes) + 24 * len(self.pieces)
        head += -head % 16
        out = bytearray(b'WRD2' + struct.pack('<3I', len(self.pictures), len(self.meshes), len(self.pieces)))
        for w, h, at in self.pictures:
            out += struct.pack('<3I', w, h, at + head)
        for name, first, count in self.meshes:
            out += struct.pack('<24s2I', name.encode(), first, count)
        for p in self.pieces:
            out += struct.pack('<iI4I', p[0], p[1], p[2], p[3], p[4] + head, p[5] + head)
        out += bytes(head - len(out))
        path.write_bytes(bytes(out) + self.blob)


def _uvs(p, count):
    return p['attrs']['TEXCOORD_0'][0] if 'TEXCOORD_0' in p['attrs'] else [(0.0, 0.0)] * count


def make(level, out, gear, wrenches):
    """`gear`, `wrenches`: the folders of the props made for the game (assets/gear, assets/wrenches)."""
    scale = parts.SCALE
    mobys, original = level / 'mobys', courier.SOURCE
    ratchet = parts.Glb.read(mobys / 'moby_0.glb')
    pose, pack, notes = Pose(ratchet, scale), Pack(), []

    def where(uri, folders):
        name = Path(uri).name
        if name.startswith('ratchet_'):
            name = name[8:]
        return next((f / name for f in folders if (f / name).is_file()), None)

    def skinned(look):
        """A look on his skeleton, in the model's units."""
        done = []
        for p in look:
            attrs = p['attrs']
            values = attrs['POSITION'][0]
            normals = attrs['NORMAL'][0] if 'NORMAL' in attrs else [(0, 0, 1)] * len(values)
            places, facing = [], []
            for v, n, joints, weights in zip(values, normals, attrs['JOINTS_0'][0], attrs['WEIGHTS_0'][0]):
                at, to, total = [0.0] * 3, [0.0] * 3, sum(weights) or 1
                for j, w in zip(joints, weights):
                    if w:
                        a, b = pose.on(j, [v[k] * scale - pose.bind[j][k] for k in range(3)], n, True)
                        for k in range(3):
                            at[k] += a[k] * w / total
                            to[k] += b[k] * w / total
                places.append(at)
                facing.append(to)
            path = where(p['uri'], (original, level / 'textures')) if p['uri'] else None
            done.append((places, facing, _uvs(p, len(values)), p['tris'], path, METAL if p['metal'] else 0))
        return done

    def held(path, joint, move=(0, 0, 0), size=1.0, textures=(), flags=0, own=False):
        """A prop fixed to a joint."""
        done = []
        for p in parts.Glb.read(path).prims():
            values = p['attrs']['POSITION'][0]
            normals = p['attrs']['NORMAL'][0] if 'NORMAL' in p['attrs'] else [(0, 0, 1)] * len(values)
            placed = [pose.on(joint, [v[k] * size + move[k] for k in range(3)], n, own) for v, n in zip(values, normals)]
            uri = p['uri']
            folders = tuple(textures) + (path.parent, original, gear.parent / 'textures', level / 'textures')
            done.append(([a for a, _ in placed], [b for _, b in placed], _uvs(p, len(values)), p['tris'],
                         where(uri, folders) if uri else None, flags | (METAL if p['metal'] else 0)))
        return done

    def add(name, make_it):
        """What cannot be made (a file the extraction does not have) is left out, and its choice shown by name alone."""
        try:
            pack.mesh(name, make_it())
        except Exception as error:
            notes.append(f'no {name}: {type(error).__name__}: {error}')

    def split(number):
        g = parts.Glb.read(mobys / f'moby_{number}.glb')
        return parts.split(g.prims(), parts.head_joints(g))

    def boots():
        """His regular boots (class 2675) on his feet's joints: a boot's joints 1 to 4 are his ankle's to his toes'."""
        done = []
        try:
            boot = parts.Glb.read(mobys / 'moby_2675.glb')
            for side in BOOTS:
                to, at = ratchet.bind_position(side[1]), boot.bind_position(1)
                for p in boot.prims():
                    p = parts.moved(p, *[a - b for a, b in zip(to, at)])
                    joints = p['attrs']['JOINTS_0']
                    p['attrs']['JOINTS_0'] = ([tuple(side[min(j, 4)] for j in v) for v in joints[0]],) + tuple(joints[1:])
                    done.append(p)
        except Exception as error:
            notes.append(f'no regular boots: {type(error).__name__}: {error}')
            return []
        return done

    shoes = boots()

    def shod(look):
        """The first three armors' looks have bare feet, under the boots the game puts on him."""
        return parts.split(look, {j for side in BOOTS for j in side[1:]})[0] + shoes if shoes else look

    body, face = split(0)
    add('face', lambda: skinned(face))
    add('body-0', lambda: skinned(shod(body)))
    for tier in (1, 2, 3, 4):
        add(f'body-{tier}', lambda: skinned(shod(split(6000 + tier)[0]) if tier < 3 else split(6000 + tier)[0]))
    add('hat-carbonox', lambda: skinned(split(6004)[1]))
    suit, tail = courier.undersuit(ratchet, scale)
    add('body-courier', lambda: skinned(suit + tail))
    dark, head = courier.wraith(ratchet, scale, face)
    add('body-wraith', lambda: skinned(dark))
    add('face-wraith', lambda: skinned(head))
    add('body-wraith-bare', lambda: skinned(courier.wraith_bare(ratchet, scale)))
    add('body-shade', lambda: skinned(courier.shade(ratchet, scale)))
    add('body-shade-hooded', lambda: skinned(courier.shade(ratchet, scale, True)))
    add('body-frost', lambda: skinned(courier.frost(ratchet, scale)))
    add('body-frost-hooded', lambda: skinned(courier.frost(ratchet, scale, True)))
    add('body-santa', lambda: skinned(courier.santa(ratchet, scale)))
    add('body-knight', lambda: skinned(courier.knight(ratchet, scale)))
    add('body-knight-hooded', lambda: skinned(courier.knight(ratchet, scale, True)))
    add('body-clock', lambda: skinned(courier.clock(ratchet, scale)))
    add('face-hooded', lambda: skinned(courier.without_ears(ratchet, scale, face)))

    def pieces(stem, names):
        done = []
        for n in names:
            done += held(gear / (stem + n + '.glb'), courier.PLATES[stem + n], flags=ADDED | BOTH * (n == 'glow-sun') if 'glow' in n else 0,
                         own=stem + n in ('santa-hat', 'santa-beard', 'clock-orrery', 'clock-glow-sun', 'clock-glow-eyes'))
        return done

    def works(*names):
        """The Clockwork Armor's wheels, as they are made."""
        done = []
        for n in names:
            if (n == 'orrery') == (len(names) == 1):
                done += held(original / f'clock-works-{n}.glb', courier.CLOCK_WORKS[n], own=n == 'orrery')
        return done

    for name, stem in SETS.items():
        own = {'courier': courier.ARMOR, 'wraith': courier.WRAITH, 'shade': courier.SHADE, 'frost': courier.FROST,
               'santa': courier.SANTA, 'knight': courier.KNIGHT, 'clock': courier.CLOCK}[name]
        skip = ('beam-', 'ear-', 'scarf0', 'scarf1', 'speck', 'beard', 'hat', 'pompom', 'puff')
        plates = [n for n in own if n not in HEAD_PIECES and not n.startswith(skip) and own[n] is not None]
        cloak = lambda: held(original / 'knight-cape.glb', 5) if name == 'knight' else []
        gears = lambda: works(*courier.CLOCK_WORKS) if name == 'clock' else []
        add('set-' + name, lambda: pieces(stem, plates) + cloak() + gears())
    add('hat-wraith', lambda: pieces('wraith-', ('helmet', 'horns', 'sockets', 'glow-visor')))
    add('head-wraith', lambda: skinned(courier.wraith_head(ratchet, scale, face)[0]))
    add('hat-shade', lambda: pieces('shade-', ('mask', 'hood', 'glow-visor')))
    add('hat-frost', lambda: pieces('frost-', ('furnace', 'door', 'chimney', 'fire', 'glow-flame0', 'glow-eye-l', 'glow-eye-r')))

    def sleeves(stem):
        """A hood's sleeves over his own ears, from their own joints (csrc/sleeves.c) to his."""
        done, head, joints = [], pose.bind[8], (8, 41, 42, 43, 44, 45, 46)
        for p in parts.Glb.read(original / (stem + 'sleeves.glb')).prims():
            attrs = dict(p['attrs'])
            attrs['POSITION'] = ([tuple((v[k] + head[k]) / scale for k in range(3)) for v in attrs['POSITION'][0]],)
            attrs['JOINTS_0'] = ([tuple(joints[j] for j in v) for v in attrs['JOINTS_0'][0]],)
            done.append(dict(p, attrs=attrs, uri='../textures/' + p['uri']))
        return done

    for name, stem in (('shade', 'shade-'), ('frost', 'frost-'), ('knight', 'knight-')):
        add(f'ears-{name}', lambda: skinned(sleeves(stem)))
    add('hat-knight', lambda: pieces('knight-', ('helm', 'visor', 'helmtrim', 'cuffs')) + held(original / 'knight-plume.glb', 8))
    add('hat-orrery', lambda: pieces('clock-', ('orrery', 'glow-sun', 'glow-eyes')) + works('orrery'))
    add('ears-orrery', lambda: [p for name, joint in courier.CLOCK_EARS.items() for p in held(original / (name + '.glb'), joint, own=True)])
    add('hat-santa', lambda: pieces('santa-', ('hat',)) + _cap(pose, gear))
    add('mask-beard', lambda: pieces('santa-', ('beard',)) + _hung(pose, gear / 'santa-beard-tip.glb', BEARD_TIP))
    # The game's helmets and masks, and the Courier's, are kept from where the game holds a helmet.
    for name, file in (('hat-commando', 'commando'), ('hat-biker', 'biker'), ('hat-biker-bare', 'biker-bare'),
                       ('hat-courier', 'courier'), ('mask-oxygen', 'oxygen'), ('mask-courier', 'courier-mask')):
        shine = gear / (file + '-shine.glb')
        add(name, lambda: held(gear / (file + '.glb'), 8, courier.ATTACH)
            + (held(shine, 8, courier.ATTACH, flags=METAL) if shine.is_file() else []))
    try:  # what the Commando Helmet is made of, to tell by if it should look wrong
        for p in parts.Glb.read(mobys / 'moby_1290.glb').prims():
            notes.append('Commando Helmet: %s%s, %d triangles, %s' % (Path(p['uri'] or 'no picture').name, ' (shine)' if p['metal'] else '',
                                                                      len(p['tris']), p['material'].get('alphaMode', 'OPAQUE')))
    except Exception as error:
        notes.append(f'Commando Helmet: {type(error).__name__}: {error}')
    add('eyes-goggles', lambda: held(gear / 'eye-goggles.glb', 8))
    add('eyes-holo', lambda: held(gear / 'eye-emitter.glb', 8) + held(gear / 'eye-shield.glb', 8, flags=ADDED | BOTH))
    for k, number in enumerate((71, 6021, 6022)):
        add(f'wrench-{k}', lambda: held(wrenches / f'moby_{number}.glb', 56, size=scale))
    add('wrench-cane', lambda: _stored(pose, original, scale, 'candy-cane'))
    # Not its lights that turn to the camera, nor all of its lightning; its core twice, to shine.
    add('wrench-void', lambda: _stored(pose, original, scale, 'void-armor')
        + _stored(pose, original, scale, 'void-armor', ADDED, lambda j: j == 13)
        + _stored(pose, original, scale, 'void-glow', ADDED | BOTH, lambda j: j not in (15, 16, 21, 22)))
    add('wrench-dusk', lambda: _stored(pose, original, scale, 'dusk-armor', 0, lambda j: j < 14 or j > 37, 38))
    add('wrench-vow', lambda: _stored(pose, original, scale, 'vow-armor'))
    # The chimney's fire is stored round the grip's own line: small, and up to the chimney with it.
    lit = lambda v, j: v if j < 15 else (v[0] * 0.44 - 0.2572 / scale, v[1] * 0.44, v[2] * 0.33 + 0.6268 / scale)
    add('wrench-stoke', lambda: _stored(pose, original, scale, 'stoke-armor')
        + _stored(pose, original, scale, 'stoke-glow', ADDED, lambda j: j < 25, move=lit))
    add('wrench-monkey', lambda: _stored(pose, original, scale, 'monkey-armor'))
    pack.write(out / 'wardrobe' / 'wardrobe.bin')
    (out / 'wardrobe' / 'notes.txt').write_text('\n'.join(notes or ['all there']) + '\n', encoding='utf-8')


# The hat's links with the pom-pom, and the lower beard, as they hang at rest (csrc/sway.c moves them): the images of
# x, y and z, then the place, in the head joint's frame.
CAP = ((0.0988, 0.1186, 0.9880, -0.0118, 0.9929, -0.1180, -0.9950, 0.0000, 0.0995, 0.0091, 0.0148, 0.3548),
       (0.2153, 0.5367, 0.8159, -0.1168, 0.8436, -0.5241, -0.9695, 0.0175, 0.2444, 0.0146, 0.0214, 0.4101),
       (0.2919, 0.9564, 0.0060, -0.5348, 0.1684, -0.8280, -0.7929, 0.2385, 0.5607, 0.0267, 0.0515, 0.4558),
       (0.2828, 0.6453, -0.7097, -0.8218, -0.2186, -0.5262, -0.4947, 0.7320, 0.4684, 0.0430, 0.1051, 0.4562),
       (0.2124, 0.3330, -0.9187, -0.8973, -0.3059, -0.3183, -0.3870, 0.8919, 0.2338, 0.0589, 0.1412, 0.4164),
       (0.1703, 0.1755, -0.9696, -0.9195, -0.3255, -0.2205, -0.3543, 0.9291, 0.1059, 0.0708, 0.1598, 0.3650),
       (0.1703, 0.1755, -0.9696, -0.9195, -0.3255, -0.2205, -0.3543, 0.9291, 0.1059, 0.0803, 0.1697, 0.3107))
BEARD_TIP = (0.1574, 0.0000, -0.9875, 0.0000, 1.0000, 0.0000, 0.9875, -0.0000, 0.1574, 0.1549, 0.0009, -0.1299)


def _hung(pose, path, m):
    """A piece that hangs from his head by its own weight."""
    done = []
    put = lambda v: [m[k] * v[0] + m[3 + k] * v[1] + m[6 + k] * v[2] for k in range(3)]
    for p in parts.Glb.read(path).prims():
        placed = [pose.on(8, [a + m[9 + k] for k, a in enumerate(put(v))], put(n), True)
                  for v, n in zip(p['attrs']['POSITION'][0], p['attrs']['NORMAL'][0])]
        done.append(([a for a, _ in placed], [b for _, b in placed], _uvs(p, len(placed)), p['tris'],
                     path.parent / Path(p['uri']).name, 0))
    return done


def _cap(pose, gear):
    done = []
    for n, m in enumerate(CAP):
        done += _hung(pose, gear / ('santa-hat%d.glb' % n if n < 6 else 'santa-pompom.glb'), m)
    return done


def _stored(pose, original, scale, name, flags=0, on=None, cloth=None, move=lambda v, j: v):
    """The Candy Cane, the Singularity, Nightfall, Vowbreaker, the Stoker or Monkey Business as stored: at rest, in the wrench's grip joint, whose place in the wrench is this.
    `on`: only what hangs on such joints; `cloth`: from that joint on it hangs straight down; `move`: takes a place of a joint's elsewhere."""
    grip = (-0.0077, -0.1032, -0.0301)
    done = []
    for p in parts.Glb.read(original / (name + '.glb')).prims():
        # The grip's x, y and z are the wrench's -y, -z and x.
        turned = lambda v: (v[2], -v[0], -v[1])
        joints = p['attrs']['JOINTS_0'][0]
        placed = [pose.on(56, [a * scale + b for a, b in zip(turned(move(v, j[0])), grip)], turned(n))
                  for v, n, j in zip(p['attrs']['POSITION'][0], p['attrs']['NORMAL'][0], joints)]
        if cloth is not None:
            foot = -0.148 / scale
            tied = pose.on(56, [a * scale + b for a, b in zip(turned((0, 0, foot)), grip)], (0, 0, 1))[0]
            for i, (v, j) in enumerate(zip(p['attrs']['POSITION'][0], joints)):
                if j[0] >= cloth:
                    down, strip = (foot - v[2]) * scale, -1 if j[0] < cloth + 7 else 1
                    placed[i] = ([tied[0] + v[1] * scale + 0.10 * down, tied[1] + v[0] * scale + strip * (0.10 * down + 0.5 * down * down),
                                  tied[2] - down], [1.0 if p['attrs']['NORMAL'][0][i][1] > 0 else -1.0, 0.0, 0.2])
        tris = p['tris'] if on is None else [f for f in p['tris'] if all(on(joints[v][0]) for v in f)]
        done.append(([a for a, _ in placed], [b for _, b in placed], _uvs(p, len(placed)), tris,
                     original / Path(p['uri']).name, flags))
    return done
