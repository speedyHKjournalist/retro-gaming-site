# Retro Gaming Site

A browser-based retro gaming site built on v86, with OpenGL and legacy Direct3D/DirectDraw proxies rendered by v86’s optional WebGPU graphics bundle.

Build and sync the runtime before serving a fresh checkout; see [graphics runtime setup](glbridge/README.md).

## Site structure

- `index.html` + `library.js`: responsive game library. Cards are sorted by the current visitor's play count stored in `localStorage`.
- `game.html?id=<game-id>` + `app.js`: shared game detail/emulator page. Every game has its own stable URL without duplicating the v86 UI.
- Common emulator controls: save state, load state, insert CD, eject CD, and full screen.
- Diablo II, KartRider, Road Rash, and Ballance links from the game library enable the COM file-transfer UI automatically with `v8ft=1`.
- MapleStory opens [ReMaple](ReMaple.html). The Wasm client and a private Cosmic world run in the browser. Use **Start Game**, sign in with `admin` / `admin` for a new world, then **Save and Stop** before leaving. See [setup and deployment](docs/remaple-local.md).

For site-wide popularity across all visitors, replace the local play-count storage with a backend analytics endpoint while keeping the same sorting interface.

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
