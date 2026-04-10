// pre.js — Emscripten pre-module hook
// Loaded before the WASM runtime initialises
Module['printErr'] = function(text) { console.warn(text); };
