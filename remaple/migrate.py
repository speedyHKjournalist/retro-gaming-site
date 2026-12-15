"""Offline migration for trusted, schema-compatible Cosmic images and saves."""
import argparse
import hashlib
from pathlib import Path
import os
import selectors
import shutil
import struct
import subprocess
import tempfile
import time
import zlib

BLOCK = 4 << 20
MAGIC = 0x314C564F


def header(path):
    digest = hashlib.sha256()
    with path.open('rb') as f:
        while chunk := f.read(BLOCK):
            digest.update(hashlib.sha256(chunk).hexdigest().encode())
    return f'ReMaple-1 {digest.hexdigest()} {path.stat().st_size}'.encode().ljust(128, b'\0')


def apply_save(disk, save):
    size = disk.stat().st_size
    with save.open('rb') as src, disk.open('r+b') as dst:
        if src.read(128) != header(disk):
            raise ValueError('Wrong base or save version')
        while record := src.read(16):
            magic, offset, length, crc = struct.unpack('>4I', record)
            if (magic != MAGIC or offset % 512 or length % 512 or
                    not 0 < length <= 16 << 20 or offset + length > size):
                raise ValueError('Invalid sector range')
            data = src.read(length)
            if len(data) != length or zlib.crc32(data) != crc:
                raise ValueError('Invalid save checksum')
            dst.seek(offset)
            dst.write(data)


def save_diff(base, disk, output):
    size = base.stat().st_size
    if size != disk.stat().st_size or size > 1 << 32 or size % 512:
        raise ValueError('Unsupported disk geometry')
    with base.open('rb') as src, disk.open('rb') as dst, output.open('xb') as out:
        os.fchmod(out.fileno(), 0o600)
        out.write(header(base))
        for pos in range(0, size, BLOCK):
            before, after = src.read(BLOCK), dst.read(BLOCK)
            if before == after:
                continue
            for i in range(0, len(after), 4096):
                data = after[i:i+4096]
                if data != before[i:i+4096]:
                    out.write(struct.pack('>4I', MAGIC, pos+i, len(data), zlib.crc32(data)))
                    out.write(data)


def guest(work, commands):
    # Both disks are private scratch files. No NIC or shared host directory.
    args = ['qemu-system-x86_64', '-machine', 'q35', '-cpu', 'max', '-smp', '2',
            '-m', '2048', '-display', 'none', '-serial', 'stdio', '-monitor', 'none',
            '-nic', 'none', '-no-reboot', '-drive', 'file=guest.img,format=raw',
            '-drive', 'file=transfer.img,format=raw']
    vm = subprocess.Popen(args, cwd=work, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT)
    with selectors.DefaultSelector() as sel:
        sel.register(vm.stdout, selectors.EVENT_READ)

        def wait(token):
            deadline = time.monotonic() + 180
            buf = b''
            while time.monotonic() < deadline:
                if not sel.select(1):
                    continue
                chunk = os.read(vm.stdout.fileno(), 8192)
                if not chunk:
                    break
                buf = (buf + chunk)[-16384:]
                if token in buf:
                    return
                if b'\nSTEP_FAILED' in buf:
                    raise RuntimeError('Guest migration failed at step '+str(i+1))
            raise TimeoutError('No response from Alpine')

        try:
            wait(b'alpine:~#')
            for i, line in enumerate(commands):
                print('Guest step', i+1, flush=True)
                vm.stdin.write((line + ' && echo STEP_OK || echo STEP_FAILED\n').encode())
                vm.stdin.flush()
                wait(b'\nSTEP_OK')
            vm.stdin.write(b'sync; poweroff\n')
            vm.stdin.flush()
            if vm.wait(timeout=120):
                raise RuntimeError('Guest shutdown failed')
        finally:
            if vm.poll() is None:
                vm.terminate()
                vm.wait()


def migrate(old, save, new, output):
    if output.exists():
        raise FileExistsError(output)
    setup = [
        'unset HISTFILE && test -b /dev/sdb',
        'rc-service cosmic stop',
        'mariadb-admin ping',
        "test \"$(mariadb -BN cosmic -e 'select count(*) from accounts where loggedin<>0')\" = 0",
        'mkdir /tmp/migration && cd /tmp/migration',
        'mariadb-dump --no-data --skip-comments cosmic >ddl',
        """mariadb -BN cosmic -e "select table_name,ordinal_position,column_name,column_type,is_nullable,column_default,extra from information_schema.columns where table_schema=database() order by table_name,ordinal_position" >schema""",
        'test -s schema',
    ]
    dump = 'mariadb-dump --skip-comments --hex-blob --order-by-primary --no-create-info cosmic'
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        work = Path(tmp)
        disk = work / 'guest.img'
        with (work / 'transfer.img').open('wb') as transfer:
            transfer.truncate(256 << 20)
        shutil.copyfile(old, disk)
        apply_save(disk, save)
        print('Exporting from a private copy', flush=True)
        guest(work, setup + [
            dump + ' >data.sql',
            'sha256sum data.sql >digest',
            'tar -cf /dev/sdb schema data.sql digest',
            'rc-service mariadb stop',
        ])
        shutil.copyfile(new, disk)
        print('Checking target schema and importing', flush=True)
        guest(work, setup + [
            'mv schema target && tar -xf /dev/sdb schema data.sql digest',
            'sha256sum -c digest', 'cmp schema target',
            # Use the target DDL in a fresh database. Never merge two worlds.
            'mariadb -e "create database staged;"',
            'mariadb staged <ddl && mariadb staged <data.sql',
            dump.replace(' cosmic',' staged') + ' >check.sql',
            'cmp data.sql check.sql',
            'mariadb -e "drop database staged; drop database cosmic; create database cosmic;"',
            'mariadb cosmic <ddl && mariadb cosmic <data.sql',
            dump + ' >check.sql && cmp data.sql check.sql',
            'rc-service mariadb stop',
        ])
        result = work / 'result'
        save_diff(new, disk, result)
        os.link(result, output)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ['old', 'save', 'new', 'output']:
        parser.add_argument(key, type=Path)
    migrate(**vars(parser.parse_args()))
