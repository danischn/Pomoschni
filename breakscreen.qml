import Quickshell
import Quickshell.Wayland
import Quickshell.Io
import QtQuick.Window
import QtQuick
import QtQuick.Controls
import Qt.labs.folderlistmodel

PanelWindow {
    id: root

    WlrLayershell.layer: WlrLayer.Overlay                   // Show above fullscreen windows
    WlrLayershell.keyboardFocus: WlrKeyboardFocus.Exclusive // Take all keyboard focus
    exclusionMode : ExclusionMode.Ignore                    // Show above other panelWindows
    color: "transparent"

    property int fadeDuration: 7

    Component.onCompleted: fadeInAnim.running = true

    NumberAnimation {
        id: fadeInAnim
        target: image
        property: "opacity"
        from: 0.0
        to: 1.0
        duration: fadeDuration * 1000
    }

    NumberAnimation {
        id: fadeOutAnim
        target: image
        property: "opacity"
        from: 1.0
        to: 0.0
        duration: fadeDuration * 1000
        onFinished: Qt.quit()
    }

    // Inhibit compositors shortcut
    ShortcutInhibitor {  
        window: root
        enabled: true
    }

    // Fullscreen
    anchors {
        left: true
        right: true
        top: true
        bottom: true
    }

    FolderListModel {
        id: wallpapers
        folder: "file:///home/schnei/wallpapers"
        nameFilters: ["*.jpg", "*.png", "*.jpeg"]
        showDirs: false
        onStatusChanged: if (status == FolderListModel.Ready) {
            var index = Math.floor(Math.random() * count)
            image.source = get(index, "filePath")
        }
    }

    Process {
        id: pomodoro
        command: ["pomoschni", "status"]
        running: true
        stdout: StdioCollector {
            onStreamFinished: {
                var result = JSON.parse(text)
                var pretty_output = result.text
                var sec_remaining = result.seconds

                countdown.text = pretty_output
                if (sec_remaining == fadeDuration) fadeOutAnim.running = true
            }
        }
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: pomodoro.running = true
    }

    Image {
        property bool inverted: false

        id:image
        anchors.fill: parent
        focus: true

        Keys.onPressed: inverted = !inverted

        Text {
            id: countdown
            font.family: "JetBrains Mono Nerd Font"
            font.pixelSize: 50
            anchors.centerIn: parent
            color: image.inverted ? "black" : "white"
        }

        Button {
            background: Rectangle {
                color: "transparent"
            }
            contentItem: Text {
                id: button
                text: "Quit"
                color: image.inverted ? "black" : "white"
                font.pixelSize: hoverHandler.hovered ? 14 : 12
                font.family: "JetBrains Mono Nerd Font"
            }
            HoverHandler { id: hoverHandler }
            onClicked: Qt.quit();
        }
    }
}
