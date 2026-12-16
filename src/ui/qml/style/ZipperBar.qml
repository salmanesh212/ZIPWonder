// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Barre de progression « fermeture éclair » : le curseur avance, les dents se ferment pendant la
// compression (closing) et s'ouvrent pendant l'extraction. Sans total connu, le curseur fait des
// allers-retours lents (immobile si les animations sont réduites).
pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: bar
    property real value: 0      // 0..1, ou -1 si inconnu
    property bool closing: true
    property bool paused: false
    readonly property bool indeterminate: value < 0
    property real shown: indeterminate ? sweep : Math.max(0, Math.min(1, value))
    property real sweep: 0.3
    implicitHeight: 20
    implicitWidth: 300
    Accessible.role: Accessible.ProgressBar
    Accessible.name: qsTr("Progression")
    Accessible.description: indeterminate ? qsTr("en cours") : Math.round(shown * 100) + " %"

    readonly property real knobX: (width - knob.width) * shown

    Behavior on shown { enabled: !bar.indeterminate && !Theme.reducedMotion; NumberAnimation { duration: 160 } }

    SequentialAnimation on sweep {
        running: bar.indeterminate && !bar.paused && !Theme.reducedMotion && bar.visible
        loops: Animation.Infinite
        NumberAnimation { from: 0.05; to: 0.95; duration: 1400; easing.type: Easing.InOutCubic }
        NumberAnimation { from: 0.95; to: 0.05; duration: 1400; easing.type: Easing.InOutCubic }
    }

    // Partie gauche (avant le curseur) et droite (après), dessinées selon le sens.
    Component {
        id: closedPart
        Rectangle { radius: 3; color: bar.paused ? Theme.muted : Theme.ink }
    }
    Component {
        id: openPart
        Item {
            clip: true
            Row {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 4
                Repeater {
                    model: Math.max(0, Math.ceil(bar.width / 8) + 1)
                    Rectangle { width: 4; height: 4; radius: 1; color: Theme.lineStrong }
                }
            }
        }
    }

    Loader {
        x: 0
        width: bar.indeterminate ? 0 : bar.knobX + knob.width / 2
        height: 8
        anchors.verticalCenter: parent.verticalCenter
        sourceComponent: bar.closing ? closedPart : openPart
    }
    Loader {
        x: bar.indeterminate ? 0 : bar.knobX + knob.width / 2
        width: bar.width - x
        height: 8
        anchors.verticalCenter: parent.verticalCenter
        sourceComponent: bar.closing || bar.indeterminate ? openPart : closedPart
    }

    Rectangle {
        id: knob
        width: 14
        height: 20
        radius: 4
        x: bar.knobX
        anchors.verticalCenter: parent.verticalCenter
        color: bar.paused ? Theme.muted : Theme.accent
        Rectangle {
            anchors.centerIn: parent
            width: 6
            height: 4
            radius: 1
            color: "transparent"
            border.width: 1.5
            border.color: Theme.textOnAccent
        }
    }
}
