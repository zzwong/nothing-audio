import QtQuick
import QtQuick.Controls
import Quickshell
import Quickshell.Io
import qs.Ui

BarWidget {
    id: root
    moduleName: "io.github.zzwong.nothing-audio"
    property string label: "HP"
    property string detail: "Checking headphones…"
    implicitWidth: vertical ? barSize : text.implicitWidth + 14
    implicitHeight: vertical ? text.implicitWidth + 14 : barSize

    function refresh() {
        if (!query.running) query.running = true
    }

    Process {
        id: query
        command: ["nothing-audio", "battery", "--json"]
        stdout: StdioCollector {
            onStreamFinished: {
                try {
                    const s = JSON.parse(this.text)
                    root.label = s.connected && s.battery >= 0 ? "HP " + s.battery + "%" : "HP"
                    root.detail = s.error || "Open Nothing Audio for Linux"
                } catch (_) {
                    root.label = "HP ?"
                    root.detail = "Check nothing-audio on PATH"
                }
            }
        }
        onExited: (code, status) => {
            if (code !== 0 && code !== 1) {
                root.label = "HP ?"
                root.detail = "Check nothing-audio on PATH"
            }
        }
    }
    Timer { interval: 30000; triggeredOnStart: true; running: true; repeat: true; onTriggered: root.refresh() }
    Text {
        id: text
        anchors.centerIn: parent
        rotation: root.vertical ? 90 : 0
        text: root.label
        color: root.bar ? root.bar.foreground : "white"
        font.family: root.bar ? root.bar.fontFamily : "sans-serif"
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        ToolTip.visible: containsMouse
        ToolTip.text: root.detail
        onClicked: event => {
            if (event.button === Qt.RightButton) root.refresh()
            else Quickshell.execDetached(["nothing-audio", "desktop"])
        }
    }
}
