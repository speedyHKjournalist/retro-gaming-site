"""Read-only smoke test of the public site, run from the repository root."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import json
import re
import subprocess
import tarfile
import tempfile

SITE = 'https://retrogaming.dpdns.org'
ASSETS = 'https://resource2.19930724.xyz/game/maplestory/'


def fetch(url, *options):
    with tempfile.TemporaryDirectory() as tmp:
        headers = Path(tmp, 'headers')
        result = subprocess.run([
            'curl', '--silent', '--show-error', '--max-time', '30', '--retry', '2',
            '--dump-header', str(headers), '--output', str(Path(tmp, 'body')),
            '--write-out', '%{http_code}', *options, url
        ], check=True, capture_output=True, text=True)
        lines = headers.read_text().strip().split('\n\n')[-1].splitlines()
        values = {k.lower(): v.strip() for k, v in
                  (line.split(':', 1) for line in lines if ':' in line)}
        return int(result.stdout), values, Path(tmp, 'body').read_bytes()


def check(name):
    ref = name
    # Match the cache keys the browser actually requests.
    for page in ('index.html', 'game.html', 'ReMaple.html'):
        match = re.search(r'"(' + re.escape(name) + r'\?v=[^"]+)"', Path(page).read_text())
        if match:
            ref = match.group(1)
            break
    status, headers, body = fetch(f'{SITE}/{ref}')
    assert status == 200 and body == Path(name).read_bytes(), (name, status, len(body))
    if name.startswith('remaple/') or name == 'ReMaple.html':
        assert headers.get('cross-origin-embedder-policy') == 'require-corp', name
        assert headers.get('cross-origin-opener-policy') == 'same-origin', name
    if name.endswith(('.js', '.mjs')):
        assert 'javascript' in headers['content-type'], name
    if name.endswith('.wasm'):
        assert 'application/wasm' in headers['content-type'], name
    print('Verified', name, flush=True)


def main():
    status, headers, _ = fetch(SITE + '/game.html?id=maplestory')
    assert status in (301, 302, 307, 308) and headers['location'] == '/ReMaple.html'
    status, headers, body = fetch(SITE + '/game.html?id=warcraft3')
    assert status == 200 and body == Path('game.html').read_bytes()
    assert 'cross-origin-embedder-policy' not in headers
    with tempfile.TemporaryDirectory() as tmp:
        archive = Path(tmp, 'site.tar.gz')
        subprocess.run(['sh', 'remaple/package-site.sh', archive], check=True)
        with tarfile.open(archive) as package:
            files = package.getnames() + ['images/maplestory.jpeg', 'styles.css', 'game-assets.js']
    with ThreadPoolExecutor(4) as pool:
        list(pool.map(check, files))
    root = Path('remaple/local')
    status, _, body = fetch(ASSETS + 'manifest.json?release=s116')
    assert status == 200 and json.loads(body) == json.loads((root / 'manifest.json').read_bytes())
    meta = json.loads(body)['image']
    status, headers, body = fetch(ASSETS + meta['path'] + '?v=' + meta['sha256'],
                                  '-H', 'Origin: ' + SITE, '--range', '0-1023')
    assert headers.get('access-control-allow-origin') in ('*', SITE)
    assert status == 206 and headers['content-range'] == f"bytes 0-1023/{meta['packed']}"
    with (root / meta['path']).open('rb') as image:
        assert body == image.read(1024)
    print('Verified legacy redirect, XP route, manifest, CORS and Range')


if __name__ == '__main__':
    main()
