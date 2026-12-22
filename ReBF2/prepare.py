"""Stage a matching ReBF2 web export and package the files to copy to the site root."""
import argparse
import hashlib
from pathlib import Path
import os
import shutil
import subprocess
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--web', type=Path, default=root.parent / 'Battlefield2_Recompile/build/r2/site')
parser.add_argument('--esbuild', default=os.environ.get('ESBUILD', 'esbuild'))
parser.add_argument('--versioned-wasm', action='store_true',
                    help='Package matching Wasm files under a separate R2 prefix')
args = parser.parse_args()
web = args.web.resolve()
url = 'https://retrogamingsiteresource2.dpdns.org/game/bf2/client/'
client = root / 'ReBF2/client'
client.mkdir(exist_ok=True)
modules = ['loader.mjs', 'worker.mjs', 'io.mjs', 'render_worker.mjs']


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
    remote = f"new URL(path,'{url}')"
    if args.versioned_wasm:
        # Keep existing clients usable while the updated site rolls out.
        version = hashlib.sha256((web / 'client/build.mjs').read_bytes()).hexdigest()[:16]
        prefix = f'game/bf2/client/{version}/'
        remote = f"new URL(['bf2fx.wasm','codec.wasm','vertex.wasm'].includes(path)?'{version}/'+path:path,'{url}')"
        bundle = root / 'build/ReBF2-wasm-r2.zip'
        bundle.parent.mkdir(exist_ok=True)
        with ZipFile(bundle, 'w') as out:
            for name in ['bf2fx.wasm.br', 'codec.wasm.br', 'vertex.wasm']:
                out.write(web / 'client' / name, prefix + name.removesuffix('.br'))
        print(bundle, prefix, 'Set Content-Type application/wasm and Content-Encoding br for bf2fx and codec.')
    replace(stage / 'client/build.mjs', 'new URL(path,import.meta.url)', remote)
    replace(stage / 'loader.mjs', "new URL('./client/worker.mjs',", "new URL('./worker.mjs',")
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
files = ['ReBF2.html', 'ReBF2-isolate.js', 'ReBF2/launch.css', 'images/bf2.png',
         'index.html', 'game.html', 'app.js', 'game-assets.js', 'library.js', 'styles.css']
with ZipFile(archive, 'w', compression=ZIP_DEFLATED, compresslevel=9) as out:
    for path in [*(root / name for name in files), *(client / name for name in modules),
                 client / 'ZSTD-LICENSE', *sorted((client / 'licenses').glob('*.txt'))]:
        out.write(path, path.relative_to(root))
print(archive, archive.stat().st_size)
