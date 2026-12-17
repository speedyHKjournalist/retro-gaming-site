"use strict";

// Keep cover paths in one shared map so the library and detail page always agree.
window.RETRO_GAME_COVERS = Object.freeze({
    heros_3: "images/homm3.jpeg",
    "red-alert-2": "images/ra2.jpeg",
    yuri: "images/yuri.jpeg",
    baldurs_gate_2: "images/Baldursgate2.png",
    diablo_2: "images/diablo2.png",
    theme_hospital: "images/themehospital.jpeg",
    starcraft: "images/starcraft.jpeg",
    commandos_1: "images/commandos1.jpeg",
    Diablo_1: "images/diablo1.png",
    richman_4: "images/richman4.jpeg",
    rollercoaster_tycoon_2: "images/rollercoaster2.jpeg",
    fallout_2: "images/fallout2.jpeg",
    age_of_empires_2: "images/ageofempire2.jpeg",
    civilization_2: "images/civilization2.jpg",
    simcity_3000: "images/simcity3000.jpeg",
    need_for_speed_3: "images/nfs3.jpeg",
    roadrash: "images/roadrash.jpeg",
    ballance: "images/ballance.jpg",
    beachhead2002: "images/beachhead2002.jpg",
    dino_crisis: "images/dinocrisis.jpeg",
    resident_evil_2: "images/residentevil2.jpeg",
    bf2: "images/bf2.png",
    maplestory: "images/maplestory.jpeg",
    warcraft3: "images/warcraft3.jpg",
    kartrider: "images/kartrider.jpeg"
});

// Dedicated clients bypass the v86 detail page. Only map known library IDs.
window.RETRO_GAME_ENTRIES = new Map([
    ["maplestory", "ReMaple.html"],
    ["bf2", "https://retrogamingsiteresource2.dpdns.org/game/bf2/index.html"]
]);

// A cross-origin client cannot increment the library's local play count.
window.recordBF2Launch = function() {
    const key = "retro-gaming-site:play-counts:v1";
    try {
        const counts = JSON.parse(localStorage.getItem(key) || "{}");
        counts.bf2 = (Number(counts.bf2) || 0) + 1;
        localStorage.setItem(key, JSON.stringify(counts));
    } catch { /* Storage can be disabled. Navigation still works. */ }
};
