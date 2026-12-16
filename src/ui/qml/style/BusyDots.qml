// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Indicateur d'attente discret (trois points). Statique si les animations sont réduites.
pragma ComponentBehavior: Bound
import QtQuick

Row {
    id: root
    property color color: Theme.muted
    spacing: 4
    Accessible.role: Accessible.Animation
    Repeater {
        model: 3
        Rectangle {
            id: dot
            required property int index
            width: 5
            height: 5
            radius: 2.5
            color: root.color
            opacity: 0.35
            SequentialAnimation on opacity {
                running: root.visible && !Theme.reducedMotion
                loops: Animation.Infinite
                PauseAnimation { duration: dot.index * 160 }
                NumberAnimation { to: 1; duration: 320; easing.type: Easing.OutQuart }
                NumberAnimation { to: 0.35; duration: 480 }
                PauseAnimation { duration: (2 - dot.index) * 160 }
            }
        }
    }
}
