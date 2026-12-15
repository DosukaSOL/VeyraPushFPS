// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 DosukaSOL and the PushFPS contributors. Part of PushFPS, a modified version of Veyra.
//
// PushFPS 4.6: the controller's buttons put on other buttons (dialog key "padremap", issue 47). One
// preference, "pushPadRemap" (PushPadRemap.js reads and writes it; bridge/PushKbm.cpp gives it to the program,
// remoteplay/PushPadRemap.h applies it to every poll of the controller). For PS5 Remote Play, a capture card
// with "Control the PS5 with Remote Play", and Xbox streaming; the PS button, the sticks and the touchpad's
// fingers stay as they are.
import QtQuick
import QtQuick.Layouts
import "PushPadRemap.js" as Remap

DialogLayer {
    id: remap
    objectName: "pushfps-padremap"
    key: "padremap"
    glyph: "gamepad"
    title: qsTr("手柄按键")
    sub: qsTr("把手柄上的按键换到别的按键上：主机收到的是换过的按键")
    dialogWidth: 560

    readonly property var cfg: Remap.config(String(veyra.preferences.pushPadRemap || ""))
    readonly property bool xbox: String(veyra.preferences.pushConsole || "") === "xbox"

    function save(next) { veyra.setPreference("pushPadRemap", Remap.text(next)) }
    function label(id) {
        const x = remap.xbox
        switch (id) {
        case "cross": return x ? "A" : "✕"
        case "circle": return x ? "B" : "○"
        case "square": return x ? "X" : "□"
        case "triangle": return x ? "Y" : "△"
        case "up": return qsTr("方向键 %1").arg("↑")
        case "down": return qsTr("方向键 %1").arg("↓")
        case "left": return qsTr("方向键 %1").arg("←")
        case "right": return qsTr("方向键 %1").arg("→")
        case "l1": return x ? "LB" : "L1"
        case "r1": return x ? "RB" : "R1"
        case "l2": return x ? "LT" : "L2"
        case "r2": return x ? "RT" : "R2"
        case "l3": return x ? "LS" : "L3"
        case "r3": return x ? "RS" : "R3"
        case "options": return x ? "Menu" : "Options"
        case "create": return x ? "View" : "Create"
        case "touchpad": return qsTr("触控板")
        case "none": return qsTr("无")
        }
        return id
    }
    readonly property var targetOptions: Remap.controls.map(id => ({ id: id, label: remap.label(id) }))
        .concat([{ id: "none", label: qsTr("无") }])

    DialogGroup {
        VRow {
            objectName: "pushfps-padremap-on-row"
            label: qsTr("使用自己的按键布局")
            hint: !remap.cfg.on ? qsTr("已关闭")
                 : Remap.moved(remap.cfg) > 0 ? qsTr("已换 %1 个按键").arg(Remap.moved(remap.cfg)) : qsTr("还没有换任何按键")
            hintBelow: true
            VSwitch {
                objectName: "pushfps-padremap-on"
                checked: remap.cfg.on
                onToggled: v => remap.save(Remap.withOn(remap.cfg, v))
            }
        }
        VRow {
            objectName: "pushfps-padremap-swap-row"
            label: qsTr("交换 %1 和 %2").arg(remap.label("cross")).arg(remap.label("circle"))
            hint: qsTr("一些游戏用 %1 确认、%2 返回").arg(remap.label("circle")).arg(remap.label("cross"))
            hintBelow: true
            VButton {
                objectName: "pushfps-padremap-swap"
                text: qsTr("交换")
                onClicked: remap.save(Remap.withOn(Remap.swapped(remap.cfg, "cross", "circle"), true))
            }
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("PS 键、摇杆和触控板上的手指保持不变。用于 PS5 远程游玩、开着“用远程游玩控制 PS5”的采集卡，以及 Xbox 串流。")
            color: Theme.t3; font.family: Theme.fontUi; font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }

    DialogGroup {
        Repeater {
            model: Remap.controls
            delegate: VRow {
                id: controlRow
                required property string modelData
                readonly property string target: Remap.targetOf(remap.cfg, modelData)
                objectName: "pushfps-padremap-row-" + modelData
                label: remap.label(modelData)
                VSelect {
                    objectName: "pushfps-padremap-" + controlRow.modelData
                    implicitWidth: 170
                    title: controlRow.label
                    value: remap.label(controlRow.target)
                    options: remap.targetOptions
                    // Choosing a button turns the layout on: a change that does nothing would read as broken.
                    onPicked: id => remap.save(Remap.withOn(Remap.withTarget(remap.cfg, controlRow.modelData, String(id)), true))
                }
            }
        }
    }

    readonly property var motion: {
        try { return JSON.parse(String(veyra.preferences.pushPs5Motion || "{}")) || {} }
        catch (e) { return {} }
    }
    function setMotion(key, value) {
        const next = Object.assign({}, motion)
        next[key] = value
        veyra.setPreference("pushPs5Motion", JSON.stringify(next))
    }
    DialogSection { visible: !remap.xbox; text: "PlayStation" }
    DialogGroup {
        visible: !remap.xbox
        VRow {
            label: qsTr("触摸板额外按键")
            VSelect {
                objectName: "ps5-extra-touch"
                implicitWidth: 170
                options: [{id:"-1",label:qsTr("无")}, {id:"15",label:"Misc 1"},
                          {id:"16",label:"R4"}, {id:"17",label:"L4"}, {id:"18",label:"R5"}, {id:"19",label:"L5"},
                          {id:"21",label:"Misc 2"}, {id:"22",label:"Misc 3"}, {id:"23",label:"Misc 4"},
                          {id:"24",label:"Misc 5"}, {id:"25",label:"Misc 6"}]
                value: {
                    const picked = Array.from(options).find(o => o.id === String(remap.motion.touchSource ?? -1))
                    return picked ? picked.label : qsTr("无")
                }
                onPicked: id => remap.setMotion("touchSource", Number(id))
            }
        }
        VRow {
            label: qsTr("触摸板仅发送按下")
            VSwitch { checked: remap.motion.clickOnly === true; onToggled: v => remap.setMotion("clickOnly", v) }
        }
        VRow {
            label: qsTr("陀螺仪瞄准（映射右摇杆）")
            VSelect {
                objectName: "ps5-gyro-mode"
                implicitWidth: 170
                options: [{id:"0",label:qsTr("关闭")}, {id:"1",label:qsTr("仅按住 L2 瞄准")},
                          {id:"2",label:qsTr("始终开启")}, {id:"3",label:qsTr("L2 瞄准或 R2 开火")}]
                value: {
                    const picked = Array.from(options).find(o => o.id === String(remap.motion.mode || 0))
                    return picked ? picked.label : qsTr("关闭")
                }
                onPicked: id => remap.setMotion("mode", Number(id))
            }
        }
        VRow {
            visible: Number(remap.motion.mode || 0) > 0
            label: qsTr("灵敏度")
            VSeg {
                options: [50, 100, 150, 200].map(v => ({ id: String(v), label: v + "%" }))
                current: String(remap.motion.gain || 100)
                onPicked: id => remap.setMotion("gain", Number(id))
            }
        }
        VRow {
            visible: Number(remap.motion.mode || 0) > 0
            label: qsTr("反转 Y 轴")
            VSwitch { checked: remap.motion.invertY === true; onToggled: v => remap.setMotion("invertY", v) }
        }
        VRow {
            visible: Number(remap.motion.mode || 0) > 0
            label: qsTr("摇杆死区")
            VSeg {
                options: [0, 6, 12, 18, 24].map(v => ({ id: String(v), label: v + "%" }))
                current: String(remap.motion.deadzone ?? 12)
                onPicked: id => remap.setMotion("deadzone", Number(id))
            }
        }
    }

    actions: [{ label: qsTr("全部恢复") }, { label: qsTr("完成"), primary: true }]
    onActionTriggered: label => {
        if (label === qsTr("全部恢复")) {
            remap.save(Remap.reset(remap.cfg))
            if (!remap.xbox) veyra.setPreference("pushPs5Motion", "{}")
        }
        else remap.dialogHost.close()
    }
}
