// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import Veyra
Item {
    width: 900
    height: 1100
    Item {
        id: host
        anchors.fill: parent
        property string dialog: ""
        property real motionScale: 1
        function close() { dialog = "" }
    }
    QtObject {
        id: model
        property var state: ({})
        property var consoles: []
        property int streams: 0
        signal started()
        function load() {}
        function set(key, value) {
            const next = Object.assign({}, state)
            next[key] = value
            state = next
        }
        function connectStream() { streams++ }
    }
    XboxSourceDialog { id: panel; dialogHost: host }
    TestCase {
        name: "XboxControl"
        when: windowShown
        function init() {
            model.streams = 0
            model.state = ({signedIn: true, selected: "test", busy: false, streaming: false, gamepad: true})
            veyra.xboxControlCalls = []
            veyra.xbox = model
            host.dialog = "xbox"
            verify(panel.shown)
        }
        function cleanup() {
            host.close()
            veyra.xbox = null
        }
        function test_transport_defaults_and_availability() {
            const transport = findChild(panel, "xbox-transport")
            verify(transport !== null)
            compare(transport.current, "1")
            verify(!transport.enabled)
            model.state = Object.assign({}, model.state, {webAvailable: true})
            verify(transport.enabled)
            transport.picked("2")
            compare(model.state.transportEngine, 2)
            const hq = findChild(panel, "xbox-web-hq")
            verify(hq !== null)
            hq.toggled(true)
            compare(model.state.webHq, true)
            transport.picked("1")
            compare(transport.current, "1")
            compare(model.streams, 0)
        }
        function test_controller_only_never_opens_a_video_stream() {
            const pad = findChild(panel, "xbox-control")
            verify(pad !== null)
            verify(!pad.enabled)
            model.state = Object.assign({}, model.state, {controlAvailable: true})
            verify(pad.enabled)
            pad.toggled(true)
            model.state = Object.assign({}, model.state, {controlActive: true, busy: true})
            verify(pad.enabled && pad.checked)
            pad.toggled(false)
            compare(veyra.xboxControlCalls, [true, false])
            compare(model.streams, 0)
        }
    }
}
