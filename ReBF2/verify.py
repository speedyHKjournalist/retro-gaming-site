"""Compare the HTTPS entry and its versioned module graph with the release ZIP."""
import concurrent.futures
import re
import subprocess
from pathlib import Path
from zipfile import ZipFile

origin = 'https://retrogaming.dpdns.org/'
archive = Path(__file__).resolve().parents[1] / 'build/ReBF2-site.zip'


def verify(pair):
    path, expected = pair
    for attempt in range(2):
        body = subprocess.check_output(['curl', '--fail', '--silent', '--show-error', '--compressed',
                                        '--retry', '2', '--max-time', '45', origin + path])
        if body != expected:
            raise ValueError(f'Public content differs on request {attempt+1}: {path}')
    return path


with ZipFile(archive) as z:
    files = {name: z.read(name) for name in z.namelist()}
entry = files['ReBF2.html'].decode()
version = re.search(r'client/loader\.mjs\?v=([a-f0-9]{16})"', entry)[1]
for parent, children in [('loader', ['worker']), ('worker', ['render_worker', 'io'])]:
    source = files[f'ReBF2/client/{parent}.mjs'].decode()
    for child in children:
        if f'{child}.mjs?v={version}' not in source:
            raise ValueError(f'Unversioned or mismatched module: {child}')
        if f'ReBF2/client/{child}.mjs' not in files:
            raise ValueError(f'Missing module: {child}')
urls = [(name + ('?v='+version if name.endswith('.mjs') else ''), data)
        for name, data in files.items()]
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    for path in pool.map(verify, urls):
        print('OK x2', path)
