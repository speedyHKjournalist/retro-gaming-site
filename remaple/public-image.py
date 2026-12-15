"""Prepare a separate local-only Cosmic distribution image. Never edit the input."""
import os
import secrets
import shutil
import subprocess
import tempfile
from pathlib import Path

from migrate import guest

src = Path('linux/alpine-x86-64-Cosmic-q35.img')
dest = Path('linux/alpine-x86-64-Cosmic-public.img')
credentials = Path('linux/public-admin.private')
if dest.exists() or credentials.exists():
    raise FileExistsError('Move the prior candidate and local login record before rebuilding')


def tool(name):
    return shutil.which(name) or '/opt/homebrew/opt/e2fsprogs/sbin/' + name


# All three values are disposable. A downloadable, locally controlled VM can
# never protect privileged access. Do not reuse these values for other services.
password = secrets.token_hex(6)
pin = str(secrets.randbelow(9000) + 1000)
pic = str(secrets.randbelow(900000) + 100000)
with tempfile.TemporaryDirectory(dir=src.parent) as tmp:
    work = Path(tmp)
    disk = work / 'guest.img'
    shutil.copyfile(src, disk)
    with (work / 'transfer.img').open('wb') as f:
        f.truncate(1 << 20)
    guest(work, [
        'unset HISTFILE',
        'rc-service cosmic stop',
        """test "$(mariadb -BN cosmic -e "select count(*) from accounts where name='admin' and loggedin=0")" = 1""",
        """test "$(mariadb -BN cosmic -e 'select count(*) from accounts')" = 1""",
        """test "$(mariadb -BN cosmic -e 'select count(*) from characters')" = 1""",
        """test "$(mariadb -BN cosmic -e "select count(*) from characters c join accounts a on c.accountid=a.id where c.level=1 and c.gm=6 and c.job=0 and a.ip is null and a.email is null and a.macs is null and coalesce(a.hwid,'')=''")" = 1""",
        f"""mariadb cosmic -e "update accounts set password=sha1('{password}'),pin='{pin}',pic='{pic}'" """,
        'mariadb-dump --hex-blob cosmic >/tmp/initial.sql',
        'rc-service mariadb stop',
        'mv /var/lib/mysql /var/lib/old-mysql',
        'mkdir -m 750 /var/lib/mysql && chown mysql:mysql /var/lib/mysql',
        'mariadb-install-db --user=mysql --datadir=/var/lib/mysql',
        'rc-service mariadb start',
        """mariadb -e "create database cosmic; create user 'cosmic'@'127.0.0.1'; grant all on cosmic.* to 'cosmic'@'127.0.0.1';" """,
        'mariadb cosmic </tmp/initial.sql',
        'mariadb -h127.0.0.1 -ucosmic cosmic -e "select count(*) from accounts"',
        'rc-service mariadb stop',
        'rm -rf /var/lib/old-mysql /opt/cosmic/logs/*',
        'rm -f /tmp/initial.sql /root/.ash_history /root/.mysql_history /var/log/cosmic.log',
        'find /var/log -type f -exec truncate -s 0 {} \\;',
        'test ! -d /root/.ssh && test ! -e /etc/ssh/ssh_host_ed25519_key',
        'ln -sf /dev/null /root/.ash_history',
    ])
    part=Path(tmp)/'root.ext4'
    with disk.open('rb') as f,part.open('wb') as out:
        boot=f.read(1048576)
        shutil.copyfileobj(f,out,1<<20)
    # Recreate the journal and copy only allocated blocks.
    for command in [['e2fsck','-fn'],['tune2fs','-O','^has_journal'],['tune2fs','-j'],['e2fsck','-fn']]:
        subprocess.run([tool(command[0]),*command[1:],part],check=True)
    result=Path(tmp)/'empty.img'
    subprocess.run([tool('e2image'),'-ra','-O','1048576',part,result],check=True)
    with result.open('r+b') as f:
        f.write(boot)
        f.truncate(src.stat().st_size)
    os.link(result, dest)
    print(dest)
    with os.fdopen(os.open(credentials, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), 'w') as f:
        f.write(f'{password}\n{pin}\n{pic}\n')
