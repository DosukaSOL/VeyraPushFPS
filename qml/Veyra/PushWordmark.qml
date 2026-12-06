// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 DosukaSOL, Likely7 and the VeyraPushFPS contributors.
//
// The VeyraPushFPS wordmark as in the logo (assets/brand): "Veyra PushFPS" in a bold, upright sans, white on the dark
// themes and the theme's text colour on the light one. The name comes from the bridge (Brand.h); a space is shown
// between "Veyra" and the rest, as the logo writes it.
import QtQuick

Text {
    id: mark
    objectName: "pushfps-wordmark"
    property string name: (typeof veyra !== "undefined" && veyra) ? veyra.appName : "VeyraPushFPS"
    property real pixelSize: 30
    readonly property bool split: name.length > 5 && name.slice(0, 5) === "Veyra" && name.charAt(5) !== " "
    readonly property string shown: split ? name.slice(0, 5) + " " + name.slice(5) : name
    readonly property string family: Qt.fontFamilies().indexOf("Segoe UI Variable Display") >= 0 ? "Segoe UI Variable Display" : Theme.fontUi
    text: shown
    color: Theme.light ? Theme.t1 : "#FFFFFF"
    font.family: family
    font.pixelSize: pixelSize
    font.weight: Font.Bold
    font.letterSpacing: -0.02 * pixelSize
    Accessible.role: Accessible.Heading
    Accessible.name: name
}
