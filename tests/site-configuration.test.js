"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");

const ROOT = path.resolve(__dirname, "..");

function read(relativePath) {
    return fs.readFileSync(path.join(ROOT, relativePath), "utf8");
}

test("Warcraft III is available in both game catalogs with its cover", function() {
    const app = read("app.js");
    const library = read("library.js");
    const assets = read("game-assets.js");

    assert.doesNotMatch(app, /restoredLegacyState/);
    assert.match(app, /'warcraft3'\s*:\s*\{/);
    assert.match(app, /disk:\s*R2_URL_2 \+ '\/game\/warcraft3\/warcraft3\.img\.zst'/);
    assert.match(library, /warcraft3:\s*\["Warcraft III",\s*"2002",\s*"Strategy",\s*"Windows XP"\]/);
    assert.match(assets, /warcraft3:\s*"images\/warcraft3\.jpg"/);
    assert.equal(fs.existsSync(path.join(ROOT, "images/warcraft3.jpg")), true);
});

test("MapleStory launches the local world without a remote registration page", function() {
    const page = read("game.html");
    assert.equal(launch("maplestory").card, "ReMaple.html");
    assert.equal(launch("maplestory").legacy, "ReMaple.html");
    assert.doesNotMatch(read("app.js"), /maplestory[.]img|multidisk_maplestory/);
    assert.doesNotMatch(page + read("ReMaple.html"), /game_account_panel|register[.]html/);
});

test("Diablo II library links enable V8FT without the old save-tools hook", function() {
    const page = read("game.html");
    const app = read("app.js");
    const library = read("library.js");

    assert.match(library, /gameId === "diablo_2"/);
    assert.match(library, /query\.set\("v8ft", "1"\)/);
    assert.doesNotMatch(app, /D2 save tools|retro:game-action|save-files/);
    assert.doesNotMatch(page, /custom_controls/);
});

test("KartRider replaces Icewind Dale 1 and enables V8FT", function() {
    const app = read("app.js");
    const library = read("library.js");
    const assets = read("game-assets.js");

    assert.doesNotMatch(app, /icewind_dale_1|Icewind Dale 1/);
    assert.doesNotMatch(library, /icewind_dale_1|Icewind Dale 1/);
    assert.doesNotMatch(assets, /icewind_dale_1/);
    assert.equal(fs.existsSync(path.join(ROOT, "images/icewindale1.jpeg")), true);

    assert.match(app, /'kartrider'\s*:\s*\{/);
    assert.match(library, /kartrider:\s*\["KartRider",\s*"2004",\s*"Racing",\s*"Windows XP"\]/);
    assert.match(library, /gameId === "diablo_2" \|\| gameId === "kartrider"/);
    assert.match(assets, /kartrider:\s*"images\/kartrider\.jpeg"/);
    assert.equal(fs.existsSync(path.join(ROOT, "images/kartrider.jpeg")), true);
});

function launch(id) {
    const vm = require("node:vm");
    let legacy, link, stored;
    const page = read("game.html");
    const ctx = vm.createContext({
        URLSearchParams,
        location: { search: "?id=" + id, replace(url) { legacy = url; } },
        localStorage: { getItem() { return stored; }, setItem(key, value) { stored = value; } },
        window: { addEventListener() {} },
        document: {
            addEventListener() {},
            createElement(tag) {
                if (tag !== "a") return { appendChild() {} };
                return link = { setAttribute() {}, addEventListener(event, fn) { this[event] = fn; },
                    querySelector() { return {classList:{add() {}}}; } };
            }
        }
    });
    vm.runInContext(read("game-assets.js"), ctx);
    vm.runInContext(read("library.js"), ctx);
    vm.runInContext('createGameCard("' + id + '", GAMES_LIBRARY["' + id + '"], 0)', ctx);
    link.click?.({});
    const count = JSON.parse(stored || "{}").bf2;
    vm.runInContext(page.match(/<script>([\s\S]+?)<\/script>/)[1], ctx);
    return { card: link.href, legacy, count, total: JSON.parse(stored || "{}").bf2 };
}

test("BF2 opens the same static client from the card and legacy link", function() {
    const url = "ReBF2.html";
    assert.deepEqual(launch("bf2"), {card:url, legacy:url, count:1, total:2});
    assert.ok(fs.statSync(path.join(ROOT,"images/bf2.png")).size);
    assert.equal(launch("diablo_2").card, "game.html?id=diablo_2&v8ft=1");
    assert.equal(launch("diablo_2").legacy, undefined);
});

test("BF2 runs from a scoped local entry and loads its large binaries from R2", function() {
    const html = read("ReBF2.html");
    assert.match(html, /data-library/);
    assert.match(html, /<progress id="engine"/);
    assert.match(html, /<progress id="assets"/);
    assert.doesNotMatch(html, /<iframe|http-equiv="refresh"/);
    const loader = "ReBF2/client/loader.mjs";
    assert.ok(html.includes('src="./' + loader + '"'));
    for (const [,file] of html.matchAll(/(?:href|src)="\.\/([^"]+)"/g)) {
        if (file !== loader) assert.ok(fs.statSync(path.join(ROOT,file)).isFile(), file);
    }
    assert.ok(read(".gitignore").includes("/ReBF2/client/"));
    assert.match(read("ReBF2/prepare.py"), /resource2\.19930724\.xyz\/game\/battlefield2\/client\//);
    assert.ok(html.includes('href="https://resource2.19930724.xyz"'));
    if (fs.existsSync(path.join(ROOT,loader))) {
        const io = read("ReBF2/client/io.mjs");
        assert.ok(io.includes('https://resource2.19930724.xyz/game/battlefield2/client/'));
        assert.ok(io.includes('pack-v2.json'));
        assert.ok(io.includes('bf2-assets-v2'));
        assert.ok(read(loader).includes('scope:"./ReBF2"'));
        assert.ok(fs.existsSync(path.join(ROOT,"ReBF2-isolate.js")));
    }
});
