# ReMaple local integration

Run commands from the site root. Use a desktop Chrome profile with WebGPU, OPFS, cross-origin isolation and at least 8 GiB of free browser storage. The server is private to the browser. Keep the tab in front during startup. Background throttling can stretch the Java startup from minutes to tens of minutes.

## Prepare a development environment

1. Supply the existing bootable Cosmic image at `linux/alpine-x86-64-Cosmic.img`. Run `python3 remaple/prepare-image.py` once to make an independently checked `-q35.img` copy. The script requires e2fsprogs and expects the current MBR image with one ext4 partition at sector 2048. It changes the OpenRC MariaDB socket deadline from 10 to 90 seconds. It does not remove accounts, logs or secrets.
2. Supply a matching ReMaple release. The tested build is `nightly-8de1161e97b572e5f57b6a45e8b8c050415fa26e`. The adapter checks the expected integration points and leaves that download unchanged.
3. Supply the site's existing BIOS files. Use the site's libv86.js and v86.wasm with v86-e1000.js. The dedicated server worker hosts the existing V86 class directly so its adapter and synchronous OPFS disk API are accessible together. Do not nest another CPU worker.
4. Build the decoder with Emscripten and the sibling v86 checkout. Set EMCC and V64_DIR if their locations differ. Python 3.11+ and the zstd CLI are required for packaging.

```sh
python3 remaple/prepare-image.py
sh remaple/build-decoder.sh
python3 remaple/prepare.py --web "$HOME/Downloads/ReMaple-web/web"
python3 tests/remaple/serve.py
```

Open [the local launcher](http://127.0.0.1:8916/ReMaple.html). In **Local files**, choose the prepared disk and all 17 WZ files. On subsequent runs reselect the disk and leave the WZ picker empty. **Server check only** skips WebGPU, WZ and client startup. Use **Save and stop** before closing the page. If only the game fails, use **Retry game** to keep the server running.

## Build the starter snapshot

Use only the trusted development image with one offline admin, one level 1 GM beginner and no player data. The release builder requires QEMU with x86-64 emulation and e2fsprogs. It operates on a separate scratch disk without a NIC. It rebuilds the database directory, removes prior shell history and logs, recreates the filesystem journal, then copies allocated blocks. It will refuse to overwrite an earlier release candidate.

```sh
python3 -B remaple/public-image.py
python3 tests/remaple/audit_image.py linux/alpine-x86-64-Cosmic-public.img
```

Only the new copy has different login values. The disposable admin password, PIN and PIC are written on separate lines in `linux/public-admin.private` with owner-only permissions. Keep this file off the web server. Anyone with the guest image controls the local VM. Never reuse these credentials. The offline checks cover specific history, log, host key and address locations. They cannot certify an arbitrary third-party disk.

Open `/ReMaple.html?seed` on a fresh isolated localhost origin. Select only `linux/alpine-x86-64-Cosmic-public.img` and start in **Server check only**. After all four v083 handshakes click **Save and stop**, wait for **Snapshot saved**, then **Export starter snapshot**. Place the download in `linux/public-state.bin`. The builder checks for exactly one offline admin and one level 1 GM beginner. Always regenerate the snapshot after changing the base image, VM runtime, BIOS or hardware configuration.

The exported file contains a 4096-byte JSON header, the matching disk journal and a compressed v64 stream. Keep the exact base image. To test locally in another fresh profile, select both the image and the optional starter file. For R2 rehearsal, pass `--image linux/alpine-x86-64-Cosmic-public.img --seed linux/public-state.bin` when packing. Omitting this flag produces a cold-boot manifest.

Existing worlds ignore the starter. Normal shutdown waits for logout and disk sync, pauses the VM and commits a private snapshot to OPFS. The next boot consumes its marker before running. A refresh or crash, incompatible runtime, damaged snapshot or failed handshake triggers cold boot on the latest matching disk. A different base image requires the original disk or a separate migration. After resume the worker sets guest time and reconnects to 8484 and 7575–7577. Exported player backups contain the disk journal only.

## Test the R2 flow without uploading

```sh
python3 remaple/prepare.py --pack --image linux/alpine-x86-64-Cosmic-public.img --seed linux/public-state.bin --wz "$HOME/Downloads/wz_files"
python3 tests/remaple/verify.py
node --test tests/remaple/*.test.mjs
python3 -B tests/remaple/test_migration.py
```

Select **Local R2 rehearsal** on localhost. The staged directory `remaple/local/` corresponds to `retrogaming2/game/maplestory/`. Each file has independent Zstd frames of at most 4 MiB raw data. The loader verifies every frame against its manifest SHA-256 and uses an atomic writable stream per file. A failed transfer retries the current file up to twice. There is no byte-range resume. Downloaded WZ files and local imports share the release client's v083 cache. Returning to the published set can replace customized cached copies.

The website serves the prepared client scripts, index and decoder under `/remaple/client/`. The launcher verifies the matching same-origin JS and loads the compiled Wasm from OPFS. Deploy the site-side files together. Keep the raw Wasm on the local test server for **Local files**. Generated files, test images and archives are intentionally untracked.

Use a **fresh test profile** for fault injection. Run `python3 tests/remaple/loader.py`, open [the isolated origin](http://127.0.0.1:8917/ReMaple.html) and run `await (await import('/test.js')).run()` in its developer console. The test injects a 503 and invalid bytes, replaces the cached Base.wz, checks cache recovery, and tests a synthetic sector write and save restore. Inspect Startup logs.

## Saves and release checks

The origin owns one world. A Web Lock excludes concurrent writers. The journal header stores format version, disk length and a digest of the ordered 4 MiB chunk digests. Each write appends an offset, length, CRC32 and sector data. The disk worker flushes every two seconds. Replay drops an incomplete final record and rejects checksum errors. An unexpected shutdown can lose recent writes. The journal grows with writes, so monitor storage.

**Clear cached downloads** only removes base disks, downloaded starter states and Wasm. It retains the world, private snapshot and shared WZ cache, including custom files. Re-select the original base or download the identical version. Clearing browser site data outside the launcher can destroy the world.

### Migration and rollback

Use **Save and stop** and export the save. Keep the backup and exact original base. Use the following offline command on a trusted development machine with QEMU and at least 10 GiB free. Only use trusted disk images and saves. The guest executes local software and imports SQL. A player can continue on the original image without installing any of these tools.

```sh
python3 -B remaple/migrate.py old.img backup.rmsave new.img migrated.rmsave
```

The migration tool recreates the source world in a disposable copy, stops Cosmic and checks for offline accounts. It exports data through a private 256 MiB scratch disk and compares ordered column definitions. It tries the data in a staging database with the destination DDL, then compares ordered database dumps before and after import into the destination copy. Only after successful guest shutdown does it write a new journal. The input files remain unchanged. The tool never merges two worlds or transforms incompatible schemas. These images must have the same local root console, database configuration and Cosmic schema conventions as the tested Alpine image.

Test the new journal on a separate origin using **Import**, select the matching new base, and check characters and inventory. To roll back, import the original backup with the original image. Importing a save discards any prior VM snapshot for that world.

### Release boundary

Use only the verified objects listed in the matching manifest. Keep development disks, credentials, player data and test files outside the deployment. Check redistribution rights and use immutable version paths. Publish the manifest last. Live R2 needs HTTPS, CORS and the site's COOP/COEP headers. No public relay or Node.js gateway is used.

### Repeat the session acceptance test

Start `python3 tests/remaple/loader.py`. Use a **new, disposable browser profile** on [the test origin](http://127.0.0.1:8917/ReMaple.html). The helper confirms downloads automatically on that origin and uses the staged files. Budget at least 8 GiB of free space. Keep this run separate from the synthetic disk test. In the console run the commands one at a time.

```js
const session = await import('/session.js')
await session.run()
await session.stop()
await session.run({warm:true, retry:true})
await session.stop()
```

The first run injects a 503 and a short response on Base.wz, then checks public restore, the four handshakes and the first lit frame. Allow the login screen to appear before stopping. The second run forces client Worker construction to fail once and checks input cleanup, a single server instance, client-only retry and no new large file downloads. The returned peak is sampled origin storage use through first frame. It excludes later snapshot writes.
