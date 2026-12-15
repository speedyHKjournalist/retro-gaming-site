"""Check every staged frame and the aggregate raw digest before publishing."""
import hashlib
import json
import subprocess
from pathlib import Path

root=Path('remaple/local')
manifest=json.loads((root/'manifest.json').read_text())
assert len(manifest['wz'])==17
assert manifest['image']['path']=='server/v1/alpine-x86-64-Cosmic.img.zst'
assert 'previousImage' not in manifest
total=0
if 'seed' in manifest:
    assert manifest['seed']['path']=='server/v1/state.bin.zst'
    vm = ['libv86.js','v86.wasm','v86-e1000.js','v86-bochs-vga.js','bios/seabios.bin','bios/vgabios.bin']
    hardware = 'remaple/1:x86_64:q35:2047:bochs_vga:e1000:ahci0'
    components = [hashlib.sha256(Path(name).read_bytes()).hexdigest() for name in vm]
    runtime = hashlib.sha256('|'.join([hardware,*components]).encode()).hexdigest()
    base = hashlib.sha256(''.join(c[2] for c in manifest['image']['chunks']).encode()).hexdigest()
for item in [manifest['image'],manifest['wasm'],manifest['glue'],*([manifest['seed']] if 'seed' in manifest else []),*manifest['wz'].values()]:
    path=root/item['path']
    assert path.stat().st_size==item['packed']
    total+=item['packed']
    raw=hashlib.sha256()
    with path.open('rb') as src:
        for length,size,digest in item['chunks']:
            block=src.read(length)
            if path.suffix=='.zst':
                block=subprocess.run(['zstd','-dq','-c'],input=block,stdout=subprocess.PIPE,check=True).stdout
            assert len(block)==size and hashlib.sha256(block).hexdigest()==digest,path
            if item is manifest.get('seed') and src.tell() == length:
                meta = json.loads(block[:4096])
                assert meta['seed'] is True and meta['version'] == 1
                assert meta['baseId'] == base and meta['runtime'] == runtime
                assert meta['overlaySize'] + meta['size'] + 4096 == item['bytes']
            raw.update(block)
        assert not src.read(1) and raw.hexdigest()==item['sha256'],path
    print(path,flush=True)
print('Verified',total,'bytes')
