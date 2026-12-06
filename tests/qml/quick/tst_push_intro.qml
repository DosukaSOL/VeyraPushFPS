// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Likely7, DosukaSOL and the VeyraPushFPS contributors.
// VeyraPushFPS's startup animation (VeyraPushFpsIntro.qml): its clock, the order its parts come in, a
// held clock being a held picture, and letting go. The clock is set by hand, as a probe would.
import QtQuick
import QtTest
import Veyra
Item {
    id: root
    width: 1280; height: 800
    VeyraPushFpsIntro { id: intro; anchors.fill: parent }
    property int finishedCount: 0
    property int revealCount: 0
    Connections { target: intro; function onFinished() { root.finishedCount++ } function onRevealHome() { root.revealCount++ } }

    TestCase {
        name: "VeyraPushFpsIntro"
        when: windowShown
        function init() {
            intro.running = false; intro.dismissing = false; intro.revealed = false; intro.speed = 1; intro.opacity = 1
            intro.ms = 0; root.finishedCount = 0; root.revealCount = 0
        }
        function state() { return [intro.chevOn, intro.split, intro.built, intro.slide, intro.written, intro.bar, intro.away].join() }

        // One chevron, then a second out of it, then the gamepad, then it moves, then the wordmark.
        function test_parts_come_in_order() {
            verify(intro.total >= 2000 && intro.total <= 2800, "about two and a half seconds: " + intro.total)
            intro.ms = 0
            compare(intro.chevOn, 0); compare(intro.split, 0); compare(intro.built, 0); compare(intro.written, 0); compare(intro.away, 0)
            intro.ms = intro.splitAt - 10
            verify(intro.chevOn > 0.9, "the first chevron is there before the second comes out of it")
            compare(intro.split, 0)
            intro.ms = intro.padAt - 10
            verify(intro.split > 0.95, "the second chevron stands beside the first")
            compare(intro.built, 0)
            intro.ms = intro.slideAt
            verify(intro.band(0) > 0.99, "the gamepad builds outwards from the chevrons")
            compare(intro.slide, 0)
            verify(intro.zoom > 1.6, "the mark is larger until it moves to its place")
            intro.ms = intro.wordAt + intro.wordLen / 2
            verify(intro.built > 0.99 && intro.slide > 0.99, "the gamepad is whole and in its place")
            verify(intro.written > 0.2 && intro.written < 0.8 && intro.bar > 0.9, "the scan line writes the wordmark")
            intro.ms = intro.handoffAt
            compare(intro.written, 1); compare(intro.bar, 0); compare(intro.away, 0)
            compare(intro.zoom, 1)
            intro.ms = intro.total
            compare(intro.away, 1)
        }
        // Every value on screen is a function of the clock alone.
        function test_a_held_clock_is_a_held_picture() {
            intro.ms = 1700
            const held = state()
            wait(120)
            compare(state(), held, "a held clock is a held picture")
            // The interface the main window drives the animation through.
            for (const name of ["target", "skipText", "speed", "musicClock", "followMusic", "frames", "worstFrameMs"]) verify(intro[name] !== undefined, name)
        }
        // The logo stays inside the window at a small and a wide size.
        function test_the_logo_fits_the_window() {
            for (const size of [[900, 560], [1280, 800], [3840, 2160]]) {
                root.width = size[0]; root.height = size[1]
                verify(intro.ox + 120 * intro.s >= 0, "left edge inside at " + size)
                verify(intro.ox + 2088 * intro.s <= size[0], "right edge inside at " + size)
                verify(intro.oy + 120 * intro.s >= 0 && intro.oy + 397 * intro.s <= size[1], "inside vertically at " + size)
            }
            root.width = 1280; root.height = 800
        }
        // It runs by itself to the end; the home page is shown first, then it is finished.
        function test_it_runs_to_the_end() {
            intro.speed = 8
            intro.start()
            tryCompare(root, "finishedCount", 1, 3000)
            compare(root.revealCount, 1)
            verify(intro.frames > 2)
        }
        // A click or a key lets go at once: the home page is shown, then the animation is finished.
        function test_letting_go() {
            intro.ms = 400
            intro.start()
            intro.skip()
            verify(intro.dismissing)
            compare(root.revealCount, 1)
            tryCompare(root, "finishedCount", 1, 3000)
            intro.skip()
            compare(root.revealCount, 1, "once")
        }
    }
}
