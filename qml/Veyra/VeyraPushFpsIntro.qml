// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Likely7, DosukaSOL and the VeyraPushFPS contributors.
//
// VeyraPushFPS's startup animation, the same in both designs (about 2.2 s, then a short letting go).
// One lime chevron appears, a second slides out of it (one frame becomes two), the pixel gamepad builds
// outwards from them in rectangular rings, the mark settles into its place and a lime scan line writes
// the wordmark. The layers (veyrapushfps-intro-*.png) and every number here come from
// scripts/brand/veyrapushfps_motion.py, which also draws the README's animated logo and the videos'
// intro from the same timeline: change both together.
//
// The main window drives it as it drove the earlier intros (ms, running, dismissing, followMusic,
// frames, worstFrameMs, start(), dismiss(), frame / revealHome / finished), so the loader, "skip with a
// click or any key" and the --intro-at screenshot switch are unchanged. Every value on screen is a
// function of `ms` alone: a held `ms` is a held picture.
import QtQuick

Item {
    id: intro
    property rect target: Qt.rect(0, 0, 0, 0)     // unused: nothing glides into the home page
    property string skipText: ""
    property real ms: 0
    property bool running: false
    property real speed: 1
    property bool dismissing: false
    property var musicClock: null                  // unused: the animation keeps its own clock
    property bool followMusic: false
    property int frames: 0
    property real worstFrameMs: 0

    // The timeline (TIMES in veyrapushfps_motion.py).
    readonly property real chevAt: 80
    readonly property real chevLen: 360
    readonly property real splitAt: 360
    readonly property real splitLen: 300
    readonly property real padAt: 560
    readonly property real bandStep: 50
    readonly property real bandLen: 220
    readonly property real slideAt: 1080
    readonly property real slideLen: 480
    readonly property real wordAt: 1470
    readonly property real wordLen: 520
    readonly property real handoffAt: 2150
    readonly property real total: 2550

    signal frame()
    signal revealHome()
    signal finished()

    function start() { running = true; forceActiveFocus() }
    function skip() { dismiss() }
    function dismiss() {
        if (dismissing) return
        dismissing = true
        if (!revealed) { revealed = true; revealHome() }
        fadeOut.start()
    }
    NumberAnimation { id: fadeOut; target: intro; property: "opacity"; to: 0; duration: 200; easing.type: Easing.OutCubic; onFinished: intro.finished() }
    property bool revealed: false
    FrameAnimation {
        running: intro.running && !intro.dismissing
        onTriggered: {
            intro.frame()
            ++intro.frames
            if (intro.frames > 2) intro.worstFrameMs = Math.max(intro.worstFrameMs, frameTime * 1000)
            const step = Math.min(frameTime * 1000, 34)
            intro.ms = Math.min(intro.total, intro.ms + step * intro.speed)
            if (!intro.revealed && intro.ms >= intro.handoffAt) { intro.revealed = true; intro.revealHome() }
            if (intro.ms >= intro.total) {
                intro.running = false
                if (!intro.revealed) { intro.revealed = true; intro.revealHome() }
                intro.finished()
            }
        }
    }
    focus: true
    Keys.onPressed: event => { event.accepted = true; intro.skip() }
    TapHandler { acceptedButtons: Qt.AllButtons; onTapped: intro.skip() }

    function clamp01(x) { return x < 0 ? 0 : x > 1 ? 1 : x }
    function at(a, b) { return clamp01((ms - a) / (b - a)) }
    function outCubic(t) { return 1 - Math.pow(1 - t, 3) }
    function outExpo(t) { return t >= 1 ? 1 : 1 - Math.pow(2, -10 * t) }
    function inOutSine(t) { return (1 - Math.cos(Math.PI * t)) / 2 }
    function inOutCubic(t) { return t < 0.5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2 }
    function outBack(t) { const k = 1.6; return 1 + (k + 1) * Math.pow(t - 1, 3) + k * Math.pow(t - 1, 2) }
    function pulse(a, b) {
        const p = (ms - a) / (b - a)
        if (p <= 0 || p >= 1) return 0
        return p < 0.2 ? outCubic(p / 0.2) : Math.pow(1 - (p - 0.2) / 0.8, 2)
    }
    function band(b) { return outCubic(at(padAt + b * bandStep, padAt + b * bandStep + bandLen)) }

    readonly property real chevOn: outExpo(at(chevAt, chevAt + chevLen))
    readonly property real chevAlpha: at(chevAt, chevAt + 120)
    readonly property real split: ms > splitAt ? outBack(at(splitAt, splitAt + splitLen)) : 0
    readonly property real glow: pulse(splitAt, splitAt + 560)
    readonly property real slide: inOutCubic(at(slideAt, slideAt + slideLen))
    readonly property real zoom: 1 + 0.7 * (1 - slide)
    readonly property real sweep: inOutSine(at(wordAt, wordAt + wordLen))
    readonly property real bar: at(wordAt, wordAt + 60) * (1 - at(wordAt + wordLen, wordAt + wordLen + 140))
    readonly property real away: inOutSine(at(handoffAt, total))
    // For tests: how far the gamepad has been built (all rings), and how much of the wordmark is written.
    readonly property real built: band(8)
    readonly property real written: sweep

    // The logo's coordinate system (assets/brand/veyrapushfps-logo.png, 2216 x 518) scaled into the window.
    readonly property real s: Math.min(width * 0.62, 1100, height * 2.2) / 1968
    readonly property real ox: width / 2 - 1104 * s
    readonly property real oy: height / 2 - 258.5 * s
    readonly property real shift: 763 * (1 - slide)
    readonly property real cw: 441 / 27
    readonly property real ch: 277 / 17
    readonly property real ringX: 120 + 13.7 * cw
    readonly property real ringY: 120 + 8.5 * ch
    function mx(x) { return ox + (340.5 + shift + (x - 340.5) * zoom) * s }
    function my(y) { return oy + (258.5 + (y - 258.5) * zoom) * s }
    // The right chevron's box; the left one stands 35 units to its left.
    readonly property real chevX: 321.51
    readonly property real chevY: 213.51
    readonly property real chevW: 71.87
    readonly property real chevH: 106.98
    readonly property real wordX: 638
    readonly property real wordY: 175
    readonly property real wordW: 1458
    readonly property real wordH: 209
    readonly property real barW: 0.45 * cw
    readonly property real barX: wordX + (wordW + barW * 2) * sweep - barW
    readonly property color lime: "#A3F03A"

    Rectangle { anchors.fill: parent; color: "#0D0D0F"; opacity: 1 - intro.away }

    Item {
        id: logo
        anchors.fill: parent
        opacity: 1 - intro.away
        transform: Scale { origin.x: logo.width / 2; origin.y: logo.height / 2; xScale: 1 + 0.05 * intro.away; yScale: xScale }

        Repeater {
            model: 9
            Image {
                required property int index
                readonly property real e: intro.band(index)
                readonly property real k: 0.9 + 0.1 * e
                source: "veyrapushfps-intro-band-" + index + ".png"
                visible: e > 0
                opacity: Math.min(1, e * 2.5)
                smooth: true
                mipmap: true
                x: intro.mx(intro.ringX + (120 - intro.ringX) * k)
                y: intro.my(intro.ringY + (120 - intro.ringY) * k)
                width: 441 * k * intro.zoom * intro.s
                height: 277 * k * intro.zoom * intro.s
            }
        }
        Image {
            source: "veyrapushfps-intro-glow.png"
            visible: intro.glow > 0.01
            opacity: 0.42 * intro.glow
            readonly property real size: intro.chevH * intro.zoom * intro.s * 3.2
            width: size; height: size
            x: intro.mx(intro.chevX - 17.5 + intro.chevW / 2) - size / 2
            y: intro.my(intro.chevY + intro.chevH / 2) - size / 2
        }
        Repeater {
            model: 2
            Image {
                required property int index
                readonly property real k: (0.55 + 0.45 * intro.chevOn) * intro.zoom
                source: "veyrapushfps-intro-chevron.png"
                visible: intro.chevAlpha > 0
                opacity: intro.chevAlpha
                smooth: true
                mipmap: true
                width: intro.chevW * k * intro.s
                height: intro.chevH * k * intro.s
                x: intro.mx(intro.chevX - 35 + intro.chevW / 2 + index * 35 * intro.split) - width / 2
                y: intro.my(intro.chevY + intro.chevH / 2) - height / 2
            }
        }
        Item {
            x: intro.ox + intro.wordX * intro.s
            y: intro.oy + intro.wordY * intro.s
            width: Math.max(0, Math.min(intro.wordW, intro.barX - intro.wordX)) * intro.s
            height: intro.wordH * intro.s
            clip: true
            visible: intro.sweep > 0
            Image {
                source: "veyrapushfps-intro-word.png"
                width: intro.wordW * intro.s
                height: intro.wordH * intro.s
                smooth: true
                mipmap: true
            }
        }
        Rectangle {
            visible: intro.bar > 0.01
            readonly property real h: intro.wordH * 1.2 * intro.s
            width: 3.2 * intro.cw * intro.s
            height: h
            x: intro.ox + intro.barX * intro.s - width
            y: intro.oy + (intro.wordY + intro.wordH / 2) * intro.s - h / 2
            opacity: 0.38 * intro.bar
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: "transparent" }
                GradientStop { position: 1; color: intro.lime }
            }
        }
        Rectangle {
            visible: intro.bar > 0.01
            color: intro.lime
            opacity: intro.bar
            width: Math.max(1, intro.barW * intro.s)
            height: intro.wordH * 1.2 * intro.s
            x: intro.ox + intro.barX * intro.s
            y: intro.oy + (intro.wordY + intro.wordH / 2) * intro.s - height / 2
        }
    }
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 28
        text: intro.skipText
        color: "#FFFFFF"
        opacity: 0.42 * (1 - intro.away) * intro.at(400, 900)
        font.pixelSize: 12
    }
}
