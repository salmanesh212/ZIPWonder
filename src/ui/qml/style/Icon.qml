// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Icônes ZipWonder : grille de 24, trait de 2 px, coins arrondis. Dessinées pour ZipWonder.
import QtQuick
import QtQuick.Shapes

Item {
    id: root
    property string name: "file"
    property color color: Theme.ink
    property int size: 20
    property real stroke: 2
    property bool mirrorInRtl: false  // flèches et chevrons s'inversent en arabe

    implicitWidth: size
    implicitHeight: size
    Accessible.ignored: true

    readonly property var paths: ({
        "search": "M16 10a6 6 0 1 1-12 0a6 6 0 1 1 12 0Z M14.5 14.5L20 20",
        "settings": "M4 7h9 M17 7h3 M4 17h3 M11 17h9 M15 4.5v5 M9 14.5v5",
        "folder": "M3.5 7.5c0-.8.7-1.5 1.5-1.5h4l2 2h8c.8 0 1.5.7 1.5 1.5v8c0 .8-.7 1.5-1.5 1.5H5c-.8 0-1.5-.7-1.5-1.5Z",
        "file": "M6.5 3.5h7l4 4v13h-11Z M13.5 3.5v4h4",
        "archive": "M6.5 3.5h11v17h-11Z M12 3.5v2 M12 7.5v2 M12 11.5v2 M10.5 15.5h3v3h-3Z",
        "shield": "M12 3.5l7 2.8v5c0 4.3-2.9 7.6-7 9.2c-4.1-1.6-7-4.9-7-9.2v-5Z",
        "shieldCheck": "M12 3.5l7 2.8v5c0 4.3-2.9 7.6-7 9.2c-4.1-1.6-7-4.9-7-9.2v-5Z M9 12l2.2 2.2L15.5 10",
        "shieldAlert": "M12 3.5l7 2.8v5c0 4.3-2.9 7.6-7 9.2c-4.1-1.6-7-4.9-7-9.2v-5Z M12 8.5v4 M12 15.5v.2",
        "warning": "M12 4.5l8.5 15h-17Z M12 10v4 M12 16.8v.2",
        "check": "M5.5 12.5l4 4L18.5 7.5",
        "close": "M6.5 6.5l11 11 M17.5 6.5l-11 11",
        "chevronRight": "M9.5 6l6 6l-6 6",
        "chevronDown": "M6 9.5l6 6l6-6",
        "back": "M19 12H5 M11 6l-6 6l6 6",
        "plus": "M12 5v14 M5 12h14",
        "pause": "M9 6.5v11 M15 6.5v11",
        "play": "M8.5 6v12l9.5-6Z",
        "extract": "M12 3.5v10 M8 9.5l4 4l4-4 M4.5 14.5v5h15v-5",
        "compress": "M12 13.5v-10 M8 7.5l4-4l4 4 M4.5 14.5v5h15v-5",
        "sun": "M12 8a4 4 0 1 1 0 8a4 4 0 1 1 0-8Z M12 2.5v2 M12 19.5v2 M2.5 12h2 M19.5 12h2 M5.3 5.3l1.4 1.4 M17.3 17.3l1.4 1.4 M5.3 18.7l1.4-1.4 M17.3 6.7l1.4-1.4",
        "moon": "M19.5 14.5A8 8 0 0 1 9.5 4.5a8 8 0 1 0 10 10Z",
        "link": "M10 14a4 4 0 0 0 5.7 0l3-3a4 4 0 0 0-5.7-5.7l-1 1 M14 10a4 4 0 0 0-5.7 0l-3 3a4 4 0 0 0 5.7 5.7l1-1",
        "lock": "M8 10.5v-3a4 4 0 0 1 8 0v3 M5.5 10.5h13v10h-13Z",
        "globe": "M12 3.5a8.5 8.5 0 1 1 0 17a8.5 8.5 0 1 1 0-17Z M3.5 12h17 M12 3.5c2.8 2.6 2.8 14.4 0 17 M12 3.5c-2.8 2.6-2.8 14.4 0 17",
        "keyboard": "M3.5 6.5h17v11h-17Z M7 10h.2 M10.5 10h.2 M14 10h.2 M17 10h.2 M8 14h8",
        "home": "M4.5 11l7.5-6.5l7.5 6.5 M6.5 9.5v10h11v-10",
        "test": "M12 3.5l7 2.8v5c0 4.3-2.9 7.6-7 9.2c-4.1-1.6-7-4.9-7-9.2v-5Z M9 12l2.2 2.2L15.5 10",
        "openFolder": "M3.5 18V7c0-.8.7-1.5 1.5-1.5h4l2 2h7c.8 0 1.5.7 1.5 1.5v1.5 M3.5 18l2.5-7h15l-2.5 7Z",
        "dot": "M12 10a2 2 0 1 1 0 4a2 2 0 1 1 0-4Z",
        "info": "M12 3.5a8.5 8.5 0 1 1 0 17a8.5 8.5 0 1 1 0-17Z M12 11v5 M12 8v.2",
        "text": "M5 6.5h14 M12 6.5v12 M9 18.5h6"
    })

    Shape {
        id: shape
        width: 24
        height: 24
        anchors.centerIn: parent
        scale: root.size / 24
        preferredRendererType: Shape.CurveRenderer
        transform: Scale {
            origin.x: 12
            xScale: root.mirrorInRtl && root.LayoutMirroring.enabled ? -1 : 1
        }
        ShapePath {
            strokeColor: root.color
            strokeWidth: root.stroke
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: root.paths[root.name] || root.paths["file"] }
        }
    }
}
