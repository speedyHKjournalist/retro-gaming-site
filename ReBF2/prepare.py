"""Stage a matching ReBF2 web export and package the files to copy to the site root."""
import argparse
import hashlib
import json
from pathlib import Path
import os
import re
import shutil
import subprocess
import tempfile
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--web', type=Path, default=root.parent / 'Battlefield2_Recompile/build/r2/site')
parser.add_argument('--esbuild', default=os.environ.get('ESBUILD', 'esbuild'))
parser.add_argument('--versioned-wasm', action='store_true',
                    help='Package matching Wasm files under a separate R2 prefix')
args = parser.parse_args()
web = args.web.resolve()
url = 'https://resource2.19930724.xyz/game/battlefield2/client/'
client = root / 'ReBF2/client'
client.mkdir(exist_ok=True)
modules = ['loader.mjs', 'worker.mjs', 'io.mjs', 'render_worker.mjs']
manifest = json.loads((web / 'client/pack-v2.json').read_text())
if manifest.get('version') != 2:
    raise ValueError('ReBF2 requires a v2 export')
build = (web / 'client/build.mjs').read_bytes()
version = hashlib.sha256(build).hexdigest()[:16]
match = re.search(rb"^export const wasmVersion='([a-f0-9]{16})'$", build, re.MULTILINE)
wasm_version = match[1].decode() if match else version


def replace(path, old, new):
    text = path.read_text()
    if text.count(old) != 1:
        raise ValueError('Unexpected ReBF2 export in ' + str(path))
    path.write_text(text.replace(old, new))


# Keep the sources in the ReBF2 repo. Only the four module entry points
# need individual output files. The loader, renderer and I/O run separately.
with tempfile.TemporaryDirectory() as temp:
    stage = Path(temp)
    shutil.copytree(web / 'client', stage / 'client', ignore=shutil.ignore_patterns('*.wasm', '*.br'))
    shutil.copyfile(web / 'loader.mjs', stage / 'loader.mjs')
    remote = f"new URL(path.endsWith('.wasm')?'{wasm_version}/'+path:path,'{url}')"
    if args.versioned_wasm:
        prefix = f'game/battlefield2/client/{wasm_version}/'
        bundle = root / 'build/ReBF2-wasm-r2.zip'
        bundle.parent.mkdir(exist_ok=True)
        with ZipFile(bundle, 'w') as out:
            for name in ['bf2fx.wasm.br', 'codec.wasm.br', 'vertex.wasm', 'zstd.wasm']:
                out.write(web / 'client' / name, prefix + name.removesuffix('.br'))
        print(bundle, prefix, 'Set Content-Type application/wasm and Content-Encoding br for bf2fx and codec.')
    replace(stage / 'client/build.mjs', 'new URL(path,import.meta.url)', remote)
    replace(stage / 'loader.mjs', "new URL('./client/worker.mjs',", "new URL('./worker.mjs',")
    for parent, child in [('loader', 'worker'), ('packed', 'io'), ('render_queue', 'render_worker')]:
        path = stage / ('loader.mjs' if parent == 'loader' else f'client/{parent}.mjs')
        replace(path, f"new URL('./{child}.mjs',", f"new URL('./{child}.mjs?v={version}',")
    subprocess.run([args.esbuild, 'loader.mjs', *['client/' + name for name in modules[1:]],
                    '--define:require=undefined', '--define:module=undefined', '--bundle', '--format=esm', '--platform=browser', '--target=es2022',
                    '--minify', '--out-extension:.js=.mjs', '--outdir=dist', '--entry-names=[name]'],
                   cwd=stage, check=True)
    for name in modules:
        shutil.copyfile(stage / 'dist' / name, client / name)

shutil.copyfile(web / 'isolate.js', root / 'ReBF2-isolate.js')
shutil.copyfile(web / 'client/ZSTD-LICENSE', client / 'ZSTD-LICENSE')
shutil.copytree(web / 'licenses', client / 'licenses', dirs_exist_ok=True)
archive = root / 'build/ReBF2-site.zip'
archive.parent.mkdir(exist_ok=True)
# Limit the deployment archive to BF2. Refresh the entry only after its
# workers have been installed, including on a site with cached modules.
files = ['ReBF2-isolate.js', 'ReBF2/launch.css', 'images/bf2.png']
with ZipFile(archive, 'w', compression=ZIP_DEFLATED, compresslevel=9) as out:
    for path in [*(root / name for name in files), *(client / name for name in modules),
                 client / 'ZSTD-LICENSE', *sorted((client / 'licenses').glob('*.txt'))]:
        out.write(path, path.relative_to(root))
    html = (root / 'ReBF2.html').read_text()
    entry = ZipInfo.from_file(root / 'ReBF2.html', 'ReBF2.html')
    entry.compress_type = ZIP_DEFLATED
    out.writestr(entry, html.replace('client/loader.mjs', f'client/loader.mjs?v={version}'))
print(archive, archive.stat().st_size, version)
