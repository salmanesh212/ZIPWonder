// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Accueil : deux grandes actions côte à côte, reliées par une fermeture éclair (Compresser à
// gauche, fermée ; Extraire à droite, ouverte), puis les archives récentes.
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ZipWonder.Ui

Item {
    id: home
    signal compressFiles()
    signal compressFolder()
    signal openArchive()
    signal openRecent(string path)
    signal droppedForCompress(var urls)
    signal droppedForExtract(var urls)

    readonly property bool narrow: width < 760

    Flickable {
        anchors.fill: parent
        contentHeight: col.implicitHeight + 48
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: col
            x: home.narrow ? 24 : 64
            y: home.narrow ? 24 : 48
            width: Math.min(home.width - x * 2, 1180)
            spacing: 0

            Label {
                horizontalAlignment: Text.AlignLeft
                text: qsTr("Que voulez-vous faire ?")
                font.family: Theme.sans
                font.pixelSize: Theme.title1
                font.weight: Font.DemiBold
                color: Theme.ink
                Accessible.role: Accessible.Heading
                Layout.bottomMargin: 28
            }

            // Les deux actions principales.
            Rectangle {
                id: actions
                Layout.fillWidth: true
                Layout.preferredHeight: home.narrow ? 2 * 250 + 36 : 280
                radius: Theme.rLg
                color: Theme.surface
                border.width: 1
                border.color: Theme.line
                clip: true

                GridLayout {
                    anchors.fill: parent
                    columns: home.narrow ? 1 : 3
                    columnSpacing: 0
                    rowSpacing: 0

                    // Compresser : panneau encre.
                    Rectangle {
                        id: compressPane
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        color: compressDrop.containsDrag ? Theme.ink2 : Theme.primary
                        // Les coins arrondis suivent le sens de lecture (à droite en arabe).
                        readonly property bool rtl: Language.rtl
                        topLeftRadius: home.narrow || !rtl ? Theme.rLg : 0
                        bottomLeftRadius: !home.narrow && !rtl ? Theme.rLg : 0
                        topRightRadius: home.narrow || rtl ? Theme.rLg : 0
                        bottomRightRadius: !home.narrow && rtl ? Theme.rLg : 0
                        Behavior on color { ColorAnimation { duration: Theme.fast } }
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: home.narrow ? 28 : 36
                            spacing: 12
                            Label {
                                horizontalAlignment: Text.AlignLeft
                                text: qsTr("Compresser")
                                font.family: Theme.sans
                                font.pixelSize: Theme.display
                                font.weight: Font.DemiBold
                                color: Theme.textOnPrimary
                                Accessible.role: Accessible.Heading
                            }
                            Label {
                                horizontalAlignment: Text.AlignLeft
                                text: compressDrop.containsDrag
                                      ? qsTr("Relâchez pour préparer une archive.")
                                      : qsTr("Déposez ici des fichiers ou des dossiers pour en faire une archive %1.").arg(home.creatableNames())
                                font.family: Theme.sans
                                font.pixelSize: Theme.body
                                lineHeight: 1.15 * Theme.lineFactor
                                color: Qt.alpha(Theme.textOnPrimary, 0.78)
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                                Layout.maximumWidth: 380
                            }
                            Item { Layout.fillHeight: true }
                            RowLayout {
                                spacing: 14
                                ZwButton {
                                    id: chooseFiles
                                    text: qsTr("Choisir des fichiers")
                                    size: "large"
                                    // Bouton clair sur le panneau encre.
                                    background: Rectangle {
                                        radius: Theme.rMd
                                        color: chooseFiles.down ? Theme.line : chooseFiles.hovered ? Theme.sunken : Theme.surface
                                        FocusRing { target: chooseFiles }
                                    }
                                    onClicked: home.compressFiles()
                                }
                                KeyHint { keys: "Ctrl N"; inverted: !Theme.dark }
                            }
                            ZwButton {
                                id: folderLink
                                variant: "link"
                                size: "compact"
                                text: qsTr("ou un dossier entier")
                                contentItem: Label {
                                    horizontalAlignment: Text.AlignLeft
                                    text: folderLink.text
                                    font.family: Theme.sans
                                    font.pixelSize: Theme.small
                                    font.underline: true
                                    color: Qt.alpha(Theme.textOnPrimary, 0.85)
                                }
                                onClicked: home.compressFolder()
                            }
                        }
                        DropArea {
                            id: compressDrop
                            anchors.fill: parent
                            keys: ["text/uri-list"]
                            onDropped: (drop) => { home.droppedForCompress(drop.urls); drop.accept() }
                        }
                    }

                    // La fermeture éclair qui sépare les deux actions.
                    Item {
                        visible: !home.narrow
                        Layout.preferredWidth: 36
                        Layout.fillHeight: true
                        Accessible.ignored: true
                        // Le dessin est en coordonnées x : on le retourne en droite-gauche.
                        transform: Scale { xScale: Language.rtl ? -1 : 1; origin.x: 18 }
                        Rectangle { anchors.fill: parent; color: Theme.surface }
                        Rectangle { width: parent.width / 2; height: parent.height; color: Theme.primary }
                        Column {
                            x: 9
                            Repeater {
                                model: Math.max(0, Math.ceil(actions.height / 8))
                                Item {
                                    id: tooth
                                    required property int index
                                    width: 18
                                    height: 8
                                    Rectangle { x: 0; width: 10; height: 4; y: tooth.index % 2 ? 4 : 0; color: Theme.primary }
                                    Rectangle { x: 8; width: 10; height: 4; y: tooth.index % 2 ? 0 : 4; color: Theme.accent }
                                }
                            }
                        }
                        Rectangle {
                            anchors.centerIn: parent
                            width: 28
                            height: 42
                            radius: 6
                            color: Theme.accent
                            Rectangle {
                                anchors.centerIn: parent
                                width: 12
                                height: 8
                                radius: 2
                                color: "transparent"
                                border.width: 2
                                border.color: Theme.textOnAccent
                            }
                        }
                    }

                    // Extraire : panneau clair, accent.
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        color: extractDrop.containsDrag ? Theme.accentTint : Theme.surface
                        readonly property bool rtl: Language.rtl
                        topRightRadius: !home.narrow && !rtl ? Theme.rLg : 0
                        bottomRightRadius: home.narrow || !rtl ? Theme.rLg : 0
                        topLeftRadius: !home.narrow && rtl ? Theme.rLg : 0
                        bottomLeftRadius: home.narrow || rtl ? Theme.rLg : 0
                        Behavior on color { ColorAnimation { duration: Theme.fast } }
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: home.narrow ? 28 : 36
                            spacing: 12
                            Label {
                                horizontalAlignment: Text.AlignLeft
                                text: qsTr("Extraire")
                                font.family: Theme.sans
                                font.pixelSize: Theme.display
                                font.weight: Font.DemiBold
                                color: Theme.accent
                                Accessible.role: Accessible.Heading
                            }
                            Label {
                                horizontalAlignment: Text.AlignLeft
                                text: extractDrop.containsDrag
                                      ? qsTr("Relâchez pour ouvrir l'archive. Rien n'est écrit tant que vous n'avez pas choisi.")
                                      : qsTr("Déposez ici une archive. Elle est vérifiée avant toute écriture : rien ne sort du dossier que vous choisissez.")
                                font.family: Theme.sans
                                font.pixelSize: Theme.body
                                lineHeight: 1.15 * Theme.lineFactor
                                color: Theme.ink2
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                                Layout.maximumWidth: 400
                            }
                            Item { Layout.fillHeight: true }
                            RowLayout {
                                spacing: 14
                                ZwButton {
                                    text: qsTr("Ouvrir une archive")
                                    variant: "accent"
                                    size: "large"
                                    onClicked: home.openArchive()
                                }
                                KeyHint { keys: "Ctrl O" }
                            }
                        }
                        DropArea {
                            id: extractDrop
                            anchors.fill: parent
                            keys: ["text/uri-list"]
                            onDropped: (drop) => { home.droppedForExtract(drop.urls); drop.accept() }
                        }
                    }
                }
            }

            // Archives récentes.
            Label {
                horizontalAlignment: Text.AlignLeft
                visible: RecentArchives.items.length > 0
                text: qsTr("Récemment ouvertes")
                font.family: Theme.sans
                font.pixelSize: Theme.title3
                font.weight: Font.DemiBold
                color: Theme.ink
                Accessible.role: Accessible.Heading
                Layout.topMargin: 36
                Layout.bottomMargin: 10
            }
            RowLayout {
                visible: RecentArchives.items.length > 0
                Layout.fillWidth: true
                Layout.leftMargin: 4
                Layout.rightMargin: 4
                spacing: 16
                Repeater {
                    model: [qsTr("Nom"), qsTr("Emplacement"), qsTr("Ouverte"), qsTr("Format"), qsTr("Vérification")]
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        required property string modelData
                        required property int index
                        text: modelData
                        font.family: Theme.sans
                        font.pixelSize: Theme.caption
                        color: Theme.muted
                        Layout.preferredWidth: home.recentColumn(index)
                        Layout.fillWidth: index === 0
                        visible: !home.narrow || index === 0 || index === 4
                    }
                }
            }
            Rectangle { visible: RecentArchives.items.length > 0; Layout.fillWidth: true; Layout.topMargin: 8; Layout.preferredHeight: 1; color: Theme.line }
            Repeater {
                model: RecentArchives.items
                ItemDelegate {
                    id: recentRow
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: 46
                    enabled: modelData.exists
                    hoverEnabled: true
                    focusPolicy: Qt.StrongFocus
                    Accessible.name: modelData.name + ", " + modelData.location
                    onClicked: home.openRecent(modelData.path)
                    background: Rectangle {
                        color: recentRow.hovered ? Theme.sunken : "transparent"
                        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
                        FocusRing { target: recentRow; baseRadius: 2 }
                    }
                    contentItem: RowLayout {
                        spacing: 16
                        Label {
                            horizontalAlignment: Text.AlignLeft
                            text: recentRow.modelData.name
                            font.family: Theme.sans
                            font.pixelSize: Theme.body
                            font.weight: Font.Medium
                            color: recentRow.modelData.exists ? Theme.ink : Theme.muted
                            elide: Text.ElideMiddle
                            Layout.fillWidth: true
                            Layout.preferredWidth: home.recentColumn(0)
                        }
                        Label {
                            horizontalAlignment: Text.AlignLeft
                            visible: !home.narrow
                            text: recentRow.modelData.location
                            font.family: Theme.sans
                            font.pixelSize: Theme.body
                            color: Theme.ink2
                            elide: Text.ElideRight
                            Layout.preferredWidth: home.recentColumn(1)
                        }
                        Label {
                            horizontalAlignment: Text.AlignLeft
                            visible: !home.narrow
                            text: Fmt.relativeDay(recentRow.modelData.opened)
                            font.family: Theme.sans
                            font.pixelSize: Theme.body
                            color: Theme.ink2
                            Layout.preferredWidth: home.recentColumn(2)
                        }
                        Label {
                            horizontalAlignment: Text.AlignLeft
                            visible: !home.narrow
                            text: recentRow.modelData.format
                            font.family: Theme.mono
                            font.pixelSize: Theme.monoSize
                            color: Theme.ink
                            Layout.preferredWidth: home.recentColumn(3)
                        }
                        Item {
                            Layout.preferredWidth: home.recentColumn(4)
                            implicitHeight: 22
                            Badge {
                                anchors.verticalCenter: parent.verticalCenter
                                text: !recentRow.modelData.exists ? qsTr("Introuvable")
                                      : recentRow.modelData.flagged > 0 ? qsTr("%n à vérifier", "", recentRow.modelData.flagged)
                                      : qsTr("Sûre")
                                tone: !recentRow.modelData.exists ? "neutral" : recentRow.modelData.flagged > 0 ? "warn" : "safe"
                            }
                        }
                    }
                }
            }

            Label {
                horizontalAlignment: Text.AlignLeft
                Layout.topMargin: 40
                text: qsTr("Formats disponibles dans cette version : %1. Déposez n'importe où dans la fenêtre.").arg(Formats.supportedList)
                font.family: Theme.sans
                font.pixelSize: Theme.caption
                color: Theme.ink2
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
        }
    }

    function recentColumn(i) { return [320, 220, 110, 80, 130][i] }
    function creatableNames() {
        const names = []
        for (const f of Formats.creatable)
            if (names.indexOf(f.label.split(".")[0]) < 0)
                names.push(f.label.split(".")[0])
        return names.join(qsTr(" ou "))
    }
}
