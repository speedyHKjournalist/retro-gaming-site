"""Offline checks for the release image. Never log guest file contents."""
import argparse
import ipaddress
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


def require(ok, name):
    if not ok:
        raise ValueError('Review guest ' + name)


def audit(image):
    debugfs = shutil.which('debugfs') or '/opt/homebrew/opt/e2fsprogs/sbin/debugfs'
    with tempfile.TemporaryDirectory() as tmp:
        part = Path(tmp) / 'root.ext4'
        with image.open('rb') as src, part.open('wb') as out:
            mbr = src.read(1048576)
            require(int.from_bytes(mbr[454:458], 'little') == 2048, 'partition layout')
            shutil.copyfileobj(src, out, 1 << 20)

        def read(command):
            return subprocess.run([debugfs, '-R', command, part], capture_output=True,
                                  check=True).stdout.decode(errors='replace')

        require('/dev/null' in read('stat /root/.ash_history'), 'shell history')
        for name in ['/root/.mysql_history', '/root/.ssh', '/var/log/cosmic.log']:
            require(not read('stat ' + name), name)
        for path in ['/etc/ssh', '/opt/cosmic/logs', '/root']:
            listing = read('ls -p ' + path)
            require(not re.search(r'ssh_host_.*_key/|id_rsa|id_ed25519|\.pem/|\.log/', listing), path)
        config = read('cat /opt/cosmic/config.yaml')
        require('DB_HOST:' in config, 'Cosmic configuration')
        active = '\n'.join(line.split('#')[0] for line in config.splitlines())
        for key, expected in [('ENABLE_PIN','false'), ('ENABLE_PIC','false'), ('AUTOMATIC_REGISTER','true')]:
            require(re.findall(rf'(?m)^[ \t]*{key}:[ \t]*(\w+)[ \t]*$', active) == [expected], key)
        for value in re.findall(r'(?<![.\d])(?:\d{1,3}\.){3}\d{1,3}(?![.\d])', active):
            ip = ipaddress.ip_address(value)
            require(ip.is_loopback or ip.is_unspecified or ip in ipaddress.ip_network('192.168.86.0/24'),
                    'non-local address')
        require(not re.search(r'BEGIN .*PRIVATE KEY|https?://[^/\s]+:[^/\s]+@', active), 'secret material')
        print('Guest history, log, key path and local address checks passed')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path)
    audit(parser.parse_args().image)
