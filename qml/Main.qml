import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    visible: true
    width: 340
    height: 94
    minimumWidth: width
    maximumWidth: width
    minimumHeight: height
    maximumHeight: height
    title: "BeatBangerAuto Rework"
    color: "black"
    flags: Qt.Window | Qt.WindowTitleHint | Qt.WindowCloseButtonHint | Qt.WindowMinimizeButtonHint

    RowLayout {
        anchors.fill: parent
        anchors.margins: 15
        spacing: 15

        StatusPanel {
            Layout.fillWidth: true
        }

        ControlButton {
            Layout.preferredWidth: 64
            Layout.preferredHeight: 64
        }
    }

    Timer {
        id: cooldownTimer
        interval: 500
    }

    component StatusPanel: Column {
        spacing: 2

        Text {
            width: parent.width
            text: scanner ? scanner.statusText : "Made by Amphibi"
            font {
                pixelSize: 18
                bold: true
            }
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignVCenter
            color: "white"
            wrapMode: Text.Wrap
        }

        Text {
            width: parent.width
            text: "Game Version: " + (scanner ? scanner.gameVersion : "Not Detected")
            font {
                pixelSize: 12
                bold: false
            }
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignVCenter
            color: "#888888"
            wrapMode: Text.Wrap
        }
    }

    component ControlButton: Item {
        id: button

        enabled: !cooldownTimer.running

        Behavior on scale {
            NumberAnimation {
                duration: 100
                easing.type: Easing.OutQuart
            }
        }

        Image {
            anchors.fill: parent
            source: scanner && scanner.autoplayEnabled ? "qrc:/resources/images/btn_on.png" : "qrc:/resources/images/btn_off.png"
            fillMode: Image.PreserveAspectFit
            opacity: button.enabled ? 1.0 : 0.6
        }

        MouseArea {
            anchors.fill: parent

            onClicked: {
                if (scanner) {
                    scanner.toggle()
                    cooldownTimer.restart()
                }
            }

            onPressedChanged: {
                button.scale = pressed ? 0.85 : 1.0
            }
        }
    }
}
