"""Compare the HTTPS entry and its versioned module graph with the release ZIP."""
import concurrent.futures
import re
import subprocess
import tempfile
from pathlib import Path
from zipfile import ZipFile

origin = 'https://retrogaming.dpdns.org/'
archive = Path(__file__).resolve().parents[1] / 'build/ReBF2-site.zip'


def verify(pair):
    path, expected = pair
    for attempt in range(2):
        # A failed transfer may already have written a partial response.
        # Let curl truncate its output file on retry instead of appending to stdout.
        with tempfile.TemporaryDirectory() as tmp:
            target = Path(tmp) / 'response'
            subprocess.run(['curl', '--fail', '--silent', '--show-error', '--compressed',
                            '--retry', '2', '--retry-all-errors', '--connect-timeout', '12',
                            '--max-time', '150', '--output', target, origin + path], check=True)
            body = target.read_bytes()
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
style = re.search(r'href="\./(ReBF2/launch\.css(?:\?v=[a-zA-Z0-9_-]+)?)"', entry)[1]
urls = [(style if name == 'ReBF2/launch.css' else name + ('?v='+version if name.endswith('.mjs') else ''), data)
        for name, data in files.items()]
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    for path in pool.map(verify, urls):
        print('OK x2', path)
