import Quickshell
import Quickshell.Wayland
import Quickshell.I3
import Quickshell.Io
import QtQuick.Window
import QtQuick

PanelWindow {
    id: root
    // property var monitor: I3.focusedMonitor

    // implicitWidth: monitor.width
    // implicitHeight: monitor.height

    WlrLayershell.keyboardFocus: WlrKeyboardFocus.Exclusive
    exclusionMode : ExclusionMode.Ignore

    anchors {
        left: true
        right: true
        top: true
        bottom:true
    }

    Process {
        id: pomodoro
        command: ["pomoschni", "status"]
        running: true
        stdout: StdioCollector {
            onStreamFinished:
            countdown.text = JSON.parse(text).text || ""
        }
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: pomodoro.running = true
    }

    Image {
        id:image
        anchors.fill: parent
        source: "/home/schnei/wallpapers/11729.jpg"
        focus: true

        Keys.onPressed: {
            countdown.color = Qt.colorEqual(countdown.color, "white") ? "black" : "white"
        }

        Text {
            id: countdown
            font.family: "JetBrains Mono Nerd Font"
            font.pixelSize: 25
            anchors.centerIn: parent
            color: "white"
        }
    }
}
