"""Prepare cosmetics from the player's own PAL extraction before gameplay."""
import json
import os
import shutil
import sys
import tempfile
import traceback
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import parts

REVISION = '0.2.6'
FIT_OFFSETS = {'biker': (0, 0, 0.024), 'oxygen': (-0.012, 0, 0.046)}
MODELS = (0, 6004, 1290, 4831, 120640)

def textures(mesh, level, out):
    for image in parts.Glb.read(mesh).doc.get('images', []):
        name = Path(image['uri']).name
        if image['uri'] != '../textures/' + name:
            raise ValueError('Unexpected texture path in ' + str(mesh))
        dest = out / 'textures' / name
        dest.parent.mkdir(exist_ok=True)
        shutil.copyfile(level / 'textures' / name, dest)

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
        if name in FIT_OFFSETS:
            fitted = [parts.moved(p, *FIT_OFFSETS[name]) for p in fitted]
        parts.write_prop(mesh, fitted, name)
        textures(mesh,barlow,out)

def make_body(level, out):
    mesh = out / 'mobys/moby_6004.glb'
    mesh.parent.mkdir()
    g = parts.Glb.read(level/'mobys/moby_6004.glb')
    if g.doc.get('animations'):
        raise ValueError('Unexpected animations in ' + str(level))
    body, helmet = parts.split(g.prims(), parts.head_joints(g))
    if not body or not helmet:
        raise ValueError('Could not split Carbonox at ' + str(level))
    parts.write_class(mesh, g, body, 'moby_6004')
    (out/'classes.json').write_text(json.dumps({'moby':{'6004':{
        'mesh':'mobys/moby_6004.glb','scale':parts.SCALE}}}), encoding='utf-8')
    textures(mesh,level,out)

def fingerprint(files):
    return {str(f):[f.stat().st_size,f.stat().st_mtime_ns] for f in files}

def generate(assets, root):
    barlow = root/'level_04'
    gear_inputs=[barlow/'manifest.json']+[barlow/f'mobys/moby_{n}.glb' for n in MODELS]
    groups=[('gear', gear_inputs, barlow, assets, make_gear)]
    for level in sorted(root.glob('level_[0-9][0-9]')):
        src=level/'mobys/moby_6004.glb'
        if src.is_file(): groups.append((level.name,[src],level,assets/level.name,make_body))
    state_file=assets/'.customize-cache.json'
    try:
        state=json.loads(state_file.read_text('utf-8'))
    except (OSError,ValueError):
        state={}
    if state.get('revision') != REVISION: state={'revision':REVISION}
    changed=0
    for key, sources, level, target, make in groups:
        cached=state.get(key,{})
        names=cached.get('textures',[])
        if any(Path(n).name!=n or not n.endswith('.png') for n in names): names=[]
        inputs=fingerprint(sources+[level/'textures'/n for n in names])
        outputs=cached.get('outputs',{})
        if inputs==cached.get('inputs') and outputs and all((target/f).is_file()
                and (target/f).stat().st_size==size for f,size in outputs.items()):
            continue
        with tempfile.TemporaryDirectory(prefix='.prepare-',dir=assets) as tmp:
            out=Path(tmp)
            make(level,out)
            names=sorted(f.name for f in (out/'textures').glob('*.png'))
            outputs={}
            for f in sorted(out.rglob('*')):
                if f.is_file():
                    rel=f.relative_to(out)
                    dest=target/rel
                    dest.parent.mkdir(exist_ok=True,parents=True)
                    outputs[rel.as_posix()]=f.stat().st_size
                    os.replace(f,dest)
        state[key]={'inputs':fingerprint(sources+[level/'textures'/n for n in names]),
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
