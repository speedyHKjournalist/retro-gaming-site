"""Prepare a Q35 staging copy without modifying the source partition."""
import shutil, subprocess, tempfile
from pathlib import Path

src=Path('linux/alpine-x86-64-Cosmic.img')
dest=src.with_name(src.stem+'-q35.img')
def tool(name):
    return shutil.which(name) or '/opt/homebrew/opt/e2fsprogs/sbin/'+name
with tempfile.TemporaryDirectory(dir=src.parent) as tmp:
    part=Path(tmp)/'root.ext4'
    with src.open('rb') as f,part.open('wb') as p:
        boot=f.read(1048576)
        if int.from_bytes(boot[454:458],'little')!=2048:raise ValueError('Unexpected root partition')
        shutil.copyfileobj(f,p,1<<20)
    def debug(command):
        return subprocess.check_output([tool('debugfs'),'-R',command,str(part)])
    script=debug('cat /etc/init.d/mariadb')
    marker=b'ewaitfile 10 '
    if script.count(marker)!=1:raise ValueError('Check MariaDB startup script')
    block=int(debug('bmap /etc/init.d/mariadb 0'))
    blocksize=int(debug('stats').split(b'Block size:')[1].split()[0])
    with part.open('r+b') as f:
        f.seek(block*blocksize)
        if f.read(len(script))!=script:raise ValueError('Expected single block script')
        f.seek(block*blocksize)
        f.write(script.replace(marker,b'ewaitfile 90 '))
    if debug('cat /etc/init.d/mariadb')!=script.replace(marker,b'ewaitfile 90 '):raise ValueError('Verification failed')
    subprocess.run([tool('e2fsck'),'-fn',str(part)],check=True)
    staged=Path(tmp)/'staged.img'
    with staged.open('wb') as f,part.open('rb') as p:
        f.write(boot)
        shutil.copyfileobj(p,f,1<<20)
    staged.replace(dest)
    print(dest)
