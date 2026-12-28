// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// web_player_test.mjs: the checks of the module of the web player, `node web_player_test.mjs <module.part> <top>`. They
// call the module as the script of the page does, and read its frames from its memory (web_player.c). web_test.sh runs
// it
import { readFileSync } from "node:fs";
import { performance } from "node:perf_hooks";
import process from "node:process";
import { crc32, deflateSync } from "node:zlib";

const words = process.argv.slice(2);
const program = new WebAssembly.Module(readFileSync(words[0]));
const top = words[1];
const reads = new TextDecoder();
const writes = new TextEncoder();
let run = 0;
let failed = 0;

function checked(holds, text) {
    run += 1;
    if (!holds) {
        failed += 1;
        console.log(`  FAILED: ${text}`);
    }
}

// a player with the files of `files`, each a path and its bytes
function player(files) {
    const page = { clock: () => performance.now(), said: () => undefined };
    const calls = new WebAssembly.Instance(program, { page }).exports;
    checked(calls.player_begun() === 1, "the pool of a page opens");
    for (const [path, bytes] of files) {
        new Uint8Array(calls.memory.buffer).set([...writes.encode(path), 0], calls.player_text());
        const place = calls.player_file(bytes.length);
        checked(place !== 0, `the page takes the file ${path}`);
        new Uint8Array(calls.memory.buffer).set(bytes, place);
    }
    return calls;
}

function text(calls) {
    const room = new Uint8Array(calls.memory.buffer, calls.player_text(), 256);
    return reads.decode(room.subarray(0, room.indexOf(0)));
}

// the pixels of a frame of the play on show, each as 0xAARRGGBB
function drawn(calls, width, height, scale, left, over) {
    const place = calls.player_drawn(width, height, scale, left, over);
    return place === 0 ? new Uint32Array(0) : new Uint32Array(calls.memory.buffer, place, width * height).slice();
}

const covered = (pixels) => pixels.reduce((sum, pixel) => sum + (pixel === 0 ? 0 : 1), 0);

// a chunk of a PNG file: its length, its name, its bytes and their CRC
function chunk(name, bytes) {
    const named = Buffer.concat([Buffer.from(name), bytes]);
    const ends = Buffer.alloc(8);
    ends.writeUInt32BE(bytes.length, 0);
    ends.writeUInt32BE(crc32(named), 4);
    return Buffer.concat([ends.subarray(0, 4), named, ends.subarray(4)]);
}

// a PNG file of 2 by 2 pixels, each of them red with its whole cover
const row = [0, 255, 0, 0, 255, 255, 0, 0, 255];
const red = Buffer.concat([
    Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
    chunk("IHDR", Buffer.from([0, 0, 0, 2, 0, 0, 0, 2, 8, 6, 0, 0, 0])),
    chunk("IDAT", deflateSync(Buffer.from([...row, ...row]))),
    chunk("IEND", Buffer.alloc(0)),
]);
const skeleton = writes.encode(`skeleton look
images pics
x -20
y -20
size 40 40
fps 30
bone root
bone root.arm x 10
slot root.arm.art attachment square
skin default
attachment root.arm.art.square region path in/red width 8 height 8
end
skin other
end
animation move
time 0
root.arm.translate(px 0 0)
time 1
root.arm.translate(px 10 0)
end
animation rest export false
time 0
root.arm.translate(px 0 0)
end
`);

const files = [["page/skeleton", skeleton], ["page/pics/in/red.png", red]];
const small = player(files);
checked(small.player_opened() === 1, `a skeleton with a PNG file opens: ${text(small)}, line ${small.player_line()}`);
small.player_name();
checked(text(small) === "look", "the player gives the name of the skeleton");
checked(small.player_animations() === 2 && small.player_skins() === 2, "the player counts animations and skins");
const names = [0, 1].map((at) => {
    small.player_animation_name(at);
    return text(small);
});
const move = names.indexOf("move");
checked(move >= 0 && small.player_animation_exported(move) === 1 && small.player_animation_exported(1 - move) === 0,
    "an animation with Export off says so");
checked(small.player_animation_name(2) === 0, "a place past the animations has no name");
checked(small.player_played(move, 0) === 1, "an animation gives its seconds");
let frame = drawn(small, 40, 40, 1, 20, 20);
checked(frame[20 * 40 + 30] === 0xffff0000 && frame[20 * 40 + 20] === 0, "the PNG shows at its bone, in its color");
checked(Math.abs(covered(frame) - 64) <= 36, "the image has the size of its region");
small.player_stepped(0.5);
frame = drawn(small, 40, 40, 1, 20, 20);
checked(frame[20 * 40 + 35] === 0xffff0000 && frame[20 * 40 + 29] === 0, "a step moves the image");
checked(Math.abs(small.player_time() - 0.5) < 1e-9, "the time follows the steps");
small.player_stepped(0.75);
checked(Math.abs(small.player_time() - 0.25) < 1e-9, "an animation loops");
small.player_sought(0.8);
checked(Math.abs(small.player_time() - 0.8) < 1e-9, "a seek puts the time");
small.player_boxed(move);
const box = [0, 1, 2, 3].map((at) => small.player_box(at));
checked(box[0] <= 6 && box[0] > -3 && box[2] >= 23 && box[2] < 33 && box[1] <= -4 && box[3] >= 4,
    `the box holds each pose of the animation: ${box}`);
checked(Math.abs(small.player_time() - 0.8) < 1e-9, "the search for the box leaves the play as it is");
frame = drawn(small, 80, 60, 2, 40, 30);
checked(frame.length === 4800 && frame[30 * 80 + 76] === 0xffff0000, "a frame takes a new size and scale");

// a WAV file of one channel at 48000 samples a second, whose 480 samples are 8192
const wave = Buffer.alloc(44 + 960);
wave.write("RIFF", 0);
wave.writeUInt32LE(36 + 960, 4);
wave.write("WAVEfmt ", 8);
[[16, 16], [24, 48000], [28, 96000], [40, 960]].forEach(([at, value]) => wave.writeUInt32LE(value, at));
[[20, 1], [22, 1], [32, 2], [34, 16]].forEach(([at, value]) => wave.writeUInt16LE(value, at));
wave.write("data", 36);
for (let at = 0; at < 480; at += 1) {
    wave.writeInt16LE(8192, 44 + at * 2);
}
const loud = player([["page/sounds/hit.wav", wave], ["page/skeleton", writes.encode(`skeleton a
size 8 8
fps 10
audio sounds
bone root
event hit audio hit volume 0.5 balance -1
event gone audio gone
animation beat
time 0
event hit
time 0.5
event gone
event hit volume 1 balance 0
time 1
root.translate(px 1 0)
end
`)]]);
checked(loud.player_opened() === 1, `a skeleton with a sound opens: ${text(loud)}, line ${loud.player_line()}`);
checked(loud.player_sounds() === 2 && loud.player_sound_frames(0) === 480 && loud.player_sound_frames(1) === 0,
    "the page gets the frames of a sound, and none of a sound that is not there");
const samples = new Int16Array(loud.memory.buffer, loud.player_sound(0), 4);
checked(samples.every((each) => each === 8192), "a sample goes to the left and to the right");
loud.player_played(0, 0);
loud.player_stepped(0.1);
checked(loud.player_met() === 1 && loud.player_met_sound(0) === 0 && loud.player_met_volume(0) === 0.5 &&
    loud.player_met_balance(0) === -1, "the first step meets the key at the begin, with its volume and its balance");
loud.player_stepped(0.1);
checked(loud.player_met() === 0, "a step with no key meets no sound");
loud.player_stepped(0.35);
checked(loud.player_met() === 1 && loud.player_met_volume(0) === 1, "a step meets the key that it goes over");
loud.player_stepped(0.5);
checked(loud.player_met() === 1 && loud.player_met_volume(0) === 0.5, "the next play meets its first key");
loud.player_sought(0.45);
checked(loud.player_met() === 0, "a seek meets no sound");
loud.player_stepped(0.1);
checked(loud.player_met() === 1 && loud.player_met_volume(0) === 1, "the play goes on from the place of a seek");

const none = player([["page/skeleton", skeleton]]);
checked(none.player_opened() === 1, "a skeleton with no image files opens");
const wrong = player([["page/skeleton", writes.encode("skeleton a\nsize 8 8\nfps 1\nbone root\nnothing\n")]]);
checked(wrong.player_opened() === 0 && text(wrong).length > 0 && wrong.player_line() === 5,
    `a refusal gives its reason and its line: ${text(wrong)}, ${wrong.player_line()}`);
checked(drawn(wrong, 8, 8, 1, 0, 0).length === 0, "a player with no skeleton draws nothing");

// the fighter of the example, whose art is strokes
const raze = player([["page/skeleton", readFileSync(`${top}/examples/reddo2d/raze.skeleton`)]]);
checked(raze.player_opened() === 1, `the fighter opens: ${text(raze)}, line ${raze.player_line()}`);
raze.player_played(0, 0);
raze.player_boxed(0);
const height = raze.player_box(3) - raze.player_box(1);
const scale = 900 / height;
let begun = performance.now();
let pixels = 0;
for (let each = 0; each < 60; each += 1) {
    raze.player_stepped(1 / 60);
    pixels = raze.player_drawn(1920, 1080, scale, 960, 1000);
}
const spent = (performance.now() - begun) / 60;
checked(pixels !== 0 && covered(drawn(raze, 1920, 1080, scale, 960, 1000)) > 1000, "the fighter draws at 1920 by 1080");
console.log(`  a frame of 1920 by 1080 in ${spent.toFixed(2)} ms`);
console.log(`  ${run} checks, ${failed} failed`);
process.exit(failed === 0 ? 0 : 1);
