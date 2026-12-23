# Retro Gaming Site

A browser-based retro gaming site built on v86, with OpenGL and legacy Direct3D/DirectDraw proxies rendered by v86’s optional WebGPU graphics bundle.

Build and sync the runtime before serving a fresh checkout; see [graphics runtime setup](glbridge/README.md).

## Site structure

- `index.html` + `library.js`: responsive game library. Cards are sorted by the current visitor's play count stored in `localStorage`.
- `game.html?id=<game-id>` + `app.js`: shared game detail/emulator page. Every game has its own stable URL without duplicating the v86 UI.
- Common emulator controls: save state, load state, insert CD, eject CD, and full screen.
- Diablo II, KartRider, Road Rash, and Ballance links from the game library enable the COM file-transfer UI automatically with `v8ft=1`.
- MapleStory opens [ReMaple](ReMaple.html). The Wasm client and a private Cosmic world run in the browser. Use **Start Game**, sign in with `admin` / `admin` for a new world, then **Save and Stop** before leaving. See [setup and deployment](docs/remaple-local.md).
- Battlefield 2 opens [ReBF2](ReBF2.html) and streams Wasm and game assets from R2.

For site-wide popularity across all visitors, replace the local play-count storage with a backend analytics endpoint while keeping the same sorting interface.

## Prepare ReBF2

Run `node tools/r2/export.mjs` in the sibling `Battlefield2_Recompile` checkout with a matching web build and asset manifest. Then run `python3 ReBF2/prepare.py` here with esbuild on PATH or pass `--esbuild /absolute/path/to/esbuild`. The script generates the ignored client and isolation worker and creates `build/ReBF2-site.zip`. The archive contains only ReBF2 files and its cover. For a JavaScript-only update, verify the existing R2 files with `node tools/r2/release.mjs verify` and `node tools/r2/release.mjs entry` in the sibling checkout. Deploy just the site ZIP when the asset manifest and Wasm match. New exports use a separate Wasm version for immutable URLs. For changed resources use the R2 upload script with `stage`, then `publish` after verification. The client uses versioned Wasm and the v2 manifest at `https://resource2.19930724.xyz/game/battlefield2/client/`. Extract the archive at the HTTPS site root, replacing `ReBF2.html` last.

## Tests

Run the site and ReMaple tests from the repository root.

```sh
node --test tests/*.test.js tests/remaple/*.test.mjs
```

Games:
Heros Of Might and Magic III
Red Alert 2
Red Alert 2 Yuri's Revenge
Half Life
Theme Hospital
StarCraft I
Commandos I
Diablo I
Richman 4
Rollercoaster Tycoon 2
Fallout 2
Age Of Empire II
Civilization II
CounterStrike 1.5
MapleStory v83
Warcraft III

After a ReBF2 deployment, run `python3 ReBF2/verify.py` with curl available. It checks the public entry, follows the release ZIP's versioned module URLs and compares two reads of each file with the local archive. If the entire package already matches, leave the VPS files in place. For a rollback, rebuild the previously verified revision with its matching web export, check R2 compatibility, install the modules before the entry and rerun verification. The Worker and desktop package have separate [release steps](https://github.com/MapleRecompile/ReBF2/blob/main/docs/lan-release.md).
