// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Écran d'archive : barre d'actions, arborescence, liste des éléments (les entrées à risque
// portent une pastille), panneau « Élément sélectionné » et barre d'état.
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ZipWonder.Ui

Item {
    id: screen
    required property ArchiveDocument doc
    property bool operationBusy: false
    signal extractRequested()
    signal testRequested()
    signal chooseAnother()

    readonly property bool showSidebar: width >= 820
    readonly property bool showDetails: width >= 1040
    property alias list: table

    // ------------------------------------------------------------ chargement et erreur
    ColumnLayout {
        anchors.centerIn: parent
        visible: screen.doc.state === "loading"
        spacing: 14
        BusyDots { Layout.alignment: Qt.AlignHCenter; color: Theme.accent }
        Label {
            horizontalAlignment: Text.AlignLeft
            text: qsTr("Analyse de %1…").arg(Fmt.isolate(screen.doc.fileName))
            font.family: Theme.sans
            font.pixelSize: Theme.title3
            color: Theme.ink
            Layout.alignment: Qt.AlignHCenter
        }
        Label {
            horizontalAlignment: Text.AlignLeft
            text: qsTr("Chaque chemin est vérifié avant l'affichage. Rien n'est écrit sur le disque.")
            font.family: Theme.sans
            font.pixelSize: Theme.small
            color: Theme.ink2
            Layout.alignment: Qt.AlignHCenter
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(520, parent.width - 48)
        visible: screen.doc.state === "error"
        spacing: 12
        Rectangle {
            Layout.preferredWidth: 48
            Layout.preferredHeight: 48
            radius: Theme.rLg
            color: Theme.dangerTint
            Icon { anchors.centerIn: parent; name: "warning"; size: 24; color: Theme.danger }
        }
        Label {
            horizontalAlignment: Text.AlignLeft
            text: screen.doc.errorTitle
            font.family: Theme.sans
            font.pixelSize: Theme.title2
            font.weight: Font.DemiBold
            color: Theme.ink
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            Accessible.role: Accessible.AlertMessage
        }
        Label {
            horizontalAlignment: Text.AlignLeft
            text: screen.doc.errorAction
            font.family: Theme.sans
            font.pixelSize: Theme.body
            lineHeight: 1.15 * Theme.lineFactor
            color: Theme.ink2
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        Label {
            horizontalAlignment: Text.AlignLeft
            text: Fmt.isolate(Desktop.displayPath(screen.doc.path))
            font.family: Theme.mono
            font.pixelSize: Theme.monoSize
            color: Theme.muted
            elide: Text.ElideMiddle
            Layout.fillWidth: true
        }
        RowLayout {
            Layout.topMargin: 8
            spacing: 8
            ZwButton { text: qsTr("Choisir une autre archive"); variant: "primary"; onClicked: screen.chooseAnother() }
            ZwButton { text: qsTr("Réessayer"); onClicked: screen.doc.reload() }
        }
    }

    // ------------------------------------------------------------ archive prête
    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        visible: screen.doc.state === "ready"

        // Barre d'actions.
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 64
            color: Theme.surface
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 16
                spacing: 14
                Icon { name: "archive"; size: 26; color: Theme.ink }
                ColumnLayout {
                    spacing: 1
                    Layout.fillWidth: true
                    Layout.maximumWidth: implicitWidth
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        text: screen.doc.fileName
                        font.family: Theme.sans
                        font.pixelSize: Theme.title3
                        font.weight: Font.DemiBold
                        color: Theme.ink
                        elide: Text.ElideMiddle
                        Layout.fillWidth: true
                        Accessible.role: Accessible.Heading
                    }
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        //: Emplacement · nombre d'éléments · taille de l'archive → taille extraite
                        text: qsTr("%1 · %2 · %3 → %4")
                              .arg(screen.doc.location)
                              .arg(qsTr("%n élément(s)", "", screen.doc.entryCount))
                              .arg(Fmt.size(screen.doc.archiveSize))
                              .arg(Fmt.size(screen.doc.totalSize))
                        font.family: Theme.sans
                        font.pixelSize: Theme.caption
                        color: Theme.ink2
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
                Rectangle {
                    visible: screen.width > 900
                    implicitWidth: caps.implicitWidth + 16
                    implicitHeight: 24
                    radius: Theme.rXs
                    color: Theme.sunken
                    Accessible.name: qsTr("Ce que ZipWonder sait faire avec ce format : %1").arg(caps.text)
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        id: caps
                        anchors.centerIn: parent
                        text: [screen.doc.formatName].concat(screen.doc.capabilities).join(" · ")
                        font.family: Theme.mono
                        font.pixelSize: Theme.monoSize
                        color: Theme.ink2
                    }
                }
                Item { Layout.fillWidth: true }
                ZwButton {
                    visible: screen.doc.canTest
                    text: qsTr("Tester l'archive")
                    iconName: screen.width < 700 ? "test" : ""
                    enabled: !screen.operationBusy
                    onClicked: screen.testRequested()
                    ToolTip.visible: hovered
                    ToolTip.delay: 600
                    ToolTip.text: qsTr("Relit chaque fichier et vérifie son empreinte, sans rien écrire (Ctrl T)")
                }
                ZwButton {
                    visible: screen.doc.canExtract
                    text: qsTr("Extraire…")
                    variant: "accent"
                    enabled: !screen.operationBusy
                    onClicked: screen.extractRequested()
                    ToolTip.visible: hovered
                    ToolTip.delay: 600
                    ToolTip.text: qsTr("Choisir où extraire (Ctrl E)")
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Arborescence.
            Rectangle {
                visible: screen.showSidebar
                Layout.preferredWidth: 220
                Layout.fillHeight: true
                color: Theme.sunken
                Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.line }
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    anchors.rightMargin: 9
                    spacing: 0
                    ListView {
                        id: tree
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.maximumHeight: contentHeight
                        clip: true
                        model: screen.doc.folders
                        boundsBehavior: Flickable.StopAtBounds
                        keyNavigationEnabled: true
                        activeFocusOnTab: true
                        Accessible.role: Accessible.Tree
                        Accessible.name: qsTr("Dossiers de l'archive")
                        delegate: ItemDelegate {
                            id: node
                            required property int index
                            required property string name
                            required property int depth
                            required property bool hasChildren
                            required property bool expanded
                            required property bool current
                            width: tree.width
                            height: 32
                            hoverEnabled: true
                            Accessible.role: Accessible.TreeItem
                            Accessible.name: name
                            Accessible.selected: current
                            onClicked: screen.doc.folders.activate(node.index)
                            background: Rectangle {
                                radius: Theme.rSm
                                color: node.current ? Theme.surface : node.hovered ? Qt.alpha(Theme.surface, 0.6) : "transparent"
                                border.width: node.current && Theme.dark ? 1 : 0
                                border.color: Theme.line
                                FocusRing { target: node; baseRadius: Theme.rSm; visible: tree.activeFocus && tree.currentIndex === node.index }
                            }
                            contentItem: RowLayout {
                                spacing: 4
                                Item { Layout.preferredWidth: node.depth * 14 }
                                AbstractButton {
                                    Layout.preferredWidth: 16
                                    Layout.preferredHeight: 16
                                    enabled: node.hasChildren
                                    opacity: node.hasChildren ? 1 : 0
                                    Accessible.name: node.expanded ? qsTr("Replier") : qsTr("Déplier")
                                    onClicked: screen.doc.folders.toggle(node.index)
                                    contentItem: Icon {
                                        name: node.expanded ? "chevronDown" : "chevronRight"
                                        mirrorInRtl: !node.expanded
                                        size: 14
                                        color: Theme.muted
                                    }
                                    background: null
                                }
                                Label {
                                    horizontalAlignment: Text.AlignLeft
                                    text: node.name
                                    font.family: Theme.sans
                                    font.pixelSize: Theme.small
                                    font.weight: node.current ? Font.DemiBold : Font.Normal
                                    color: Theme.ink
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }
                        }
                        Keys.onReturnPressed: screen.doc.folders.activate(currentIndex)
                        Keys.onSpacePressed: screen.doc.folders.toggle(currentIndex)
                    }
                    ItemDelegate {
                        id: flaggedItem
                        visible: screen.doc.flaggedCount > 0
                        Layout.fillWidth: true
                        Layout.topMargin: 14
                        Layout.preferredHeight: 34
                        hoverEnabled: true
                        focusPolicy: Qt.StrongFocus
                        Accessible.name: qsTr("À vérifier : %n élément(s)", "", screen.doc.flaggedCount)
                        onClicked: screen.doc.showFlagged()
                        background: Rectangle {
                            radius: Theme.rSm
                            color: screen.doc.flaggedView ? Theme.surface : flaggedItem.hovered ? Qt.alpha(Theme.surface, 0.6) : "transparent"
                            FocusRing { target: flaggedItem; baseRadius: Theme.rSm }
                        }
                        contentItem: RowLayout {
                            Label {
                                horizontalAlignment: Text.AlignLeft
                                text: qsTr("À vérifier")
                                font.family: Theme.sans
                                font.pixelSize: Theme.small
                                font.weight: Font.DemiBold
                                color: Theme.warnInk
                                Layout.fillWidth: true
                                leftPadding: 4
                            }
                            Badge { text: Fmt.number(screen.doc.flaggedCount); tone: "warn" }
                        }
                    }
                    Item { Layout.fillHeight: true }
                }
            }

            // Liste centrale.
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                AlertBanner {
                    visible: screen.doc.unsafeCount > 0 && !screen.doc.flaggedView
                    Layout.fillWidth: true
                    Layout.margins: 16
                    Layout.bottomMargin: 12
                    title: qsTr("%n élément(s) essaie(nt) d'écrire hors du dossier d'extraction.", "", screen.doc.unsafeCount)
                    text: qsTr("Rien ne sera extrait sans votre accord : vous choisirez quoi faire au moment d'extraire.")
                    actionText: qsTr("Voir")
                    onAction: screen.doc.showFlagged()
                }

                // Fil d'Ariane.
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 12
                    Layout.rightMargin: 16
                    Layout.topMargin: screen.doc.unsafeCount > 0 && !screen.doc.flaggedView ? 0 : 10
                    Layout.preferredHeight: 34
                    spacing: 2
                    IconButton {
                        iconName: "back"
                        label: qsTr("Dossier parent (Retour arrière)")
                        enabled: screen.doc.breadcrumb.length > 1
                        opacity: enabled ? 1 : 0.35
                        box: 28
                        onClicked: screen.doc.goUp()
                        mirrorInRtl: true
                    }
                    Repeater {
                        model: screen.doc.breadcrumb
                        RowLayout {
                            id: crumb
                            required property string modelData
                            required property int index
                            spacing: 2
                            Icon {
                                visible: crumb.index > 0
                                name: "chevronRight"
                                mirrorInRtl: true
                                size: 12
                                color: Theme.muted
                            }
                            ZwButton {
                                variant: "quiet"
                                size: "compact"
                                implicitHeight: 28
                                leftPadding: 6
                                rightPadding: 6
                                text: crumb.modelData
                                enabled: crumb.index < screen.doc.breadcrumb.length - 1 && !screen.doc.flaggedView
                                opacity: 1
                                font.weight: crumb.index === screen.doc.breadcrumb.length - 1 ? Font.DemiBold : Font.Normal
                                onClicked: screen.doc.goToCrumb(crumb.index)
                            }
                        }
                    }
                    Item { Layout.fillWidth: true }
                }

                // En-têtes de colonnes (cliquables pour trier).
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 34
                    color: Theme.surface
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
                    Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: Theme.line }
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 16
                        spacing: 12
                        SortHeader { text: qsTr("Nom"); key: "name"; Layout.fillWidth: true }
                        SortHeader { text: qsTr("Taille"); key: "size"; numeric: true; Layout.preferredWidth: 80 }
                        SortHeader { text: qsTr("Compressé"); key: ""; numeric: true; Layout.preferredWidth: 90; visible: screen.width > 700 }
                        SortHeader { text: qsTr("Modifié"); key: "modified"; Layout.preferredWidth: 110; visible: screen.width > 600 }
                    }
                }

                ListView {
                    id: table
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: screen.doc.entries
                    currentIndex: screen.doc.selectedRow
                    boundsBehavior: Flickable.StopAtBounds
                    activeFocusOnTab: true
                    focus: true
                    keyNavigationEnabled: false
                    reuseItems: true
                    ScrollBar.vertical: ScrollBar {}
                    Accessible.role: Accessible.List
                    Accessible.name: qsTr("Contenu de %1").arg(screen.doc.folderTitle)

                    Keys.onUpPressed: screen.doc.select(Math.max(0, screen.doc.selectedRow - 1))
                    Keys.onDownPressed: screen.doc.select(Math.min(count - 1, screen.doc.selectedRow + 1))
                    Keys.onReturnPressed: screen.doc.openRow(screen.doc.selectedRow)
                    Keys.onEnterPressed: screen.doc.openRow(screen.doc.selectedRow)
                    Keys.onPressed: (event) => {
                        if (event.key === Qt.Key_Backspace) { screen.doc.goUp(); event.accepted = true }
                        else if (event.key === Qt.Key_Home) { screen.doc.select(0); event.accepted = true }
                        else if (event.key === Qt.Key_End) { screen.doc.select(count - 1); event.accepted = true }
                    }
                    onCurrentIndexChanged: if (currentIndex >= 0) positionViewAtIndex(currentIndex, ListView.Contain)

                    delegate: ItemDelegate {
                        id: row
                        required property int index
                        required property string name
                        required property bool isDir
                        required property var size
                        required property var compressed
                        required property var modified
                        required property string badge
                        required property int risk
                        readonly property bool selected: index === screen.doc.selectedRow
                        width: table.width
                        height: Theme.rowHeight + 1
                        hoverEnabled: true
                        focusPolicy: Qt.NoFocus
                        Accessible.role: Accessible.ListItem
                        Accessible.name: (badge !== "" ? badge + ", " : "") + name
                        Accessible.selected: selected
                        onClicked: { screen.doc.select(index); table.forceActiveFocus() }
                        onDoubleClicked: screen.doc.openRow(index)
                        background: Rectangle {
                            color: row.selected ? Theme.accentTint
                                 : row.risk === 2 ? Theme.warnTint
                                 : row.hovered ? Theme.sunken : "transparent"
                            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
                            Rectangle {
                                anchors.fill: parent
                                color: "transparent"
                                border.width: 2
                                border.color: Theme.focus
                                visible: row.selected && table.activeFocus
                            }
                        }
                        contentItem: RowLayout {
                            spacing: 12
                            Icon {
                                name: row.isDir ? "folder" : "file"
                                size: 16
                                color: row.isDir ? Theme.ink2 : Theme.muted
                            }
                            Badge {
                                visible: row.badge !== ""
                                text: row.badge
                                tone: row.risk === 2 ? "warn" : "neutral"
                                radius: Theme.rXs
                            }
                            Label {
                                horizontalAlignment: Text.AlignLeft
                                text: row.risk > 0 && row.badge !== "" ? Fmt.isolate(row.name) : row.name
                                font.family: row.risk === 2 ? Theme.mono : Theme.sans
                                font.pixelSize: row.risk === 2 ? Theme.monoSize : Theme.body
                                color: Theme.ink
                                elide: Text.ElideMiddle
                                Layout.fillWidth: true
                            }
                            Label {
                                text: row.size >= 0 ? Fmt.size(row.size) : "—"
                                font.family: Theme.sans
                                font.pixelSize: Theme.small
                                font.features: { "tnum": 1 }
                                color: Theme.ink2
                                horizontalAlignment: Text.AlignRight
                                Layout.preferredWidth: 80
                            }
                            Label {
                                visible: screen.width > 700
                                text: row.compressed >= 0 && !(row.isDir && row.compressed === 0) ? Fmt.size(row.compressed) : "—"
                                font.family: Theme.sans
                                font.pixelSize: Theme.small
                                font.features: { "tnum": 1 }
                                color: Theme.ink2
                                horizontalAlignment: Text.AlignRight
                                Layout.preferredWidth: 90
                            }
                            Label {
                                horizontalAlignment: Text.AlignLeft
                                visible: screen.width > 600
                                text: Fmt.date(row.modified)
                                font.family: Theme.sans
                                font.pixelSize: Theme.small
                                color: Theme.ink2
                                Layout.preferredWidth: 110
                            }
                        }
                    }

                    Label {
                        horizontalAlignment: Text.AlignLeft
                        anchors.centerIn: parent
                        visible: table.count === 0
                        text: qsTr("Ce dossier est vide.")
                        font.family: Theme.sans
                        font.pixelSize: Theme.body
                        color: Theme.muted
                    }
                }

                // Barre d'état.
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    color: Theme.surface
                    Rectangle { width: parent.width; height: 1; color: Theme.line }
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 16
                        spacing: 20
                        Label {
                            horizontalAlignment: Text.AlignLeft
                            text: screen.doc.flaggedView ? qsTr("%n élément(s) à vérifier", "", table.count)
                                                         : qsTr("%n élément(s) ici", "", table.count)
                            font.family: Theme.sans
                            font.pixelSize: Theme.caption
                            color: Theme.ink2
                        }
                        Label {
                            horizontalAlignment: Text.AlignLeft
                            visible: screen.doc.selectedRow >= 0
                            text: qsTr("1 sélectionné")
                            font.family: Theme.sans
                            font.pixelSize: Theme.caption
                            color: Theme.ink2
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            horizontalAlignment: Text.AlignLeft
                            visible: screen.doc.totalSize > 0 && screen.doc.archiveSize > 0
                            // Une archive plus grosse que son contenu (petits fichiers) donnerait un taux
                            // négatif comme « −2 067 % » : on dit simplement qu'il n'y a pas de gain.
                            text: screen.doc.archiveSize >= screen.doc.totalSize
                                  ? qsTr("Aucun gain de taille")
                                  : qsTr("Taux de compression : %1").arg(Fmt.percent(1 - screen.doc.archiveSize / screen.doc.totalSize))
                            font.family: Theme.sans
                            font.pixelSize: Theme.caption
                            color: Theme.ink2
                        }
                    }
                }
            }

            // Panneau de détails.
            DetailsPanel {
                visible: screen.showDetails
                Layout.preferredWidth: 300
                Layout.fillHeight: true
                doc: screen.doc
            }
        }
    }

    component SortHeader: AbstractButton {
        id: header
        property string key: ""
        property bool numeric: false
        readonly property bool active: key !== "" && screen.doc.sortKey === key
        enabled: key !== ""
        hoverEnabled: true
        focusPolicy: key !== "" ? Qt.TabFocus : Qt.NoFocus
        implicitHeight: 34
        Accessible.role: Accessible.ColumnHeader
        Accessible.name: text + (active ? (screen.doc.sortAscending ? qsTr(", tri croissant") : qsTr(", tri décroissant")) : "")
        onClicked: screen.doc.sortBy(key)
        background: FocusRing { target: header; baseRadius: 2; anchors.margins: 0 }
        contentItem: RowLayout {
            spacing: 4
            layoutDirection: header.numeric ? Qt.RightToLeft : Qt.LeftToRight
            Label {
                horizontalAlignment: Text.AlignLeft
                text: header.text
                font.family: Theme.sans
                font.pixelSize: Theme.caption
                font.weight: Font.DemiBold
                color: header.active ? Theme.ink : header.hovered && header.enabled ? Theme.ink : Theme.ink2
            }
            Icon {
                visible: header.active
                name: "chevronDown"
                size: 12
                color: Theme.ink2
                rotation: screen.doc.sortAscending ? 180 : 0
            }
            Item { Layout.fillWidth: true }
        }
    }
}
