// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Panneau « Élément sélectionné » : nom enregistré tel quel, raison du signalement en phrases
// simples, puis les propriétés. En bas : le bilan de l'analyse.
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ZipWonder.Ui

Rectangle {
    id: panel
    required property ArchiveDocument doc
    readonly property var d: doc.details
    readonly property bool hasSelection: d.name !== undefined
    color: Theme.surface
    Rectangle { width: 1; height: parent.height; color: Theme.line }
    Accessible.role: Accessible.Pane
    Accessible.name: qsTr("Élément sélectionné")

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        anchors.leftMargin: 21
        spacing: 0

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: info.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ColumnLayout {
                id: info
                width: parent.width
                spacing: 0

                Label {
                    horizontalAlignment: Text.AlignLeft
                    text: panel.hasSelection ? qsTr("Élément sélectionné") : qsTr("Aucun élément sélectionné")
                    font.family: Theme.sans
                    font.pixelSize: Theme.caption
                    color: Theme.muted
                }
                Label {
                    horizontalAlignment: Text.AlignLeft
                    visible: !panel.hasSelection
                    Layout.topMargin: 10
                    Layout.fillWidth: true
                    text: qsTr("Choisissez un fichier pour voir son nom exact dans l'archive et ce que ZipWonder en fera à l'extraction.")
                    font.family: Theme.sans
                    font.pixelSize: Theme.small
                    lineHeight: 1.15 * Theme.lineFactor
                    color: Theme.ink2
                    wrapMode: Text.Wrap
                }

                Label {
                    horizontalAlignment: Text.AlignLeft
                    visible: panel.hasSelection
                    Layout.topMargin: 4
                    Layout.fillWidth: true
                    text: panel.hasSelection ? Fmt.isolate(String(panel.d.name).split(/[\\/]/).filter(s => s !== "").pop() || panel.d.name) : ""
                    font.family: Theme.sans
                    font.pixelSize: Theme.title2
                    font.weight: Font.DemiBold
                    color: Theme.ink
                    wrapMode: Text.WrapAnywhere
                    maximumLineCount: 3
                    elide: Text.ElideRight
                }

                Rectangle {
                    visible: panel.hasSelection && panel.d.storedName !== undefined
                    Layout.topMargin: 16
                    Layout.fillWidth: true
                    implicitHeight: stored.implicitHeight + 20
                    radius: Theme.rMd
                    color: Theme.sunken
                    border.width: 1
                    border.color: Theme.line
                    ColumnLayout {
                        id: stored
                        anchors.fill: parent
                        anchors.margins: 10
                        anchors.leftMargin: 12
                        spacing: 4
                        Label {
                            horizontalAlignment: Text.AlignLeft
                            text: qsTr("Nom enregistré dans l'archive")
                            font.family: Theme.sans
                            font.pixelSize: Theme.caption
                            color: Theme.ink2
                        }
                        TextEdit {
                            Layout.fillWidth: true
                            text: panel.d.storedName || ""
                            readOnly: true
                            selectByMouse: true
                            wrapMode: TextEdit.WrapAnywhere
                            font.family: Theme.mono
                            font.pixelSize: Theme.monoSize
                            color: Theme.ink
                            selectionColor: Theme.accentTint
                            selectedTextColor: Theme.ink
                            LayoutMirroring.enabled: false
                            horizontalAlignment: TextEdit.AlignLeft
                            Accessible.name: qsTr("Nom enregistré dans l'archive")
                        }
                    }
                }

                // Pourquoi c'est signalé.
                ColumnLayout {
                    visible: panel.hasSelection && (panel.d.explanations || []).length > 0
                    Layout.topMargin: 20
                    Layout.fillWidth: true
                    spacing: 6
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        text: panel.d.risk === 2 ? qsTr("Pourquoi c'est signalé") : qsTr("À savoir")
                        font.family: Theme.sans
                        font.pixelSize: Theme.small
                        font.weight: Font.DemiBold
                        color: Theme.ink
                    }
                    Repeater {
                        model: panel.d.explanations || []
                        Label {
                            horizontalAlignment: Text.AlignLeft
                            required property string modelData
                            text: modelData
                            font.family: Theme.sans
                            font.pixelSize: Theme.small
                            lineHeight: 1.15 * Theme.lineFactor
                            color: Theme.ink2
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                        }
                    }
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        visible: panel.d.finalPath !== undefined && panel.d.verdict === "renamed"
                        text: qsTr("Sera extrait sous le nom %1.").arg("<tt>" + Fmt.isolate(panel.d.finalPath || "") + "</tt>")
                        textFormat: Text.StyledText
                        font.family: Theme.sans
                        font.pixelSize: Theme.small
                        color: Theme.ink2
                        wrapMode: Text.WrapAnywhere
                        Layout.fillWidth: true
                    }
                }

                // Propriétés.
                GridLayout {
                    visible: panel.hasSelection
                    Layout.topMargin: 20
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 16
                    rowSpacing: 8
                    Repeater {
                        model: panel.properties()
                        delegate: Label {
                            horizontalAlignment: Text.AlignLeft
                            required property var modelData
                            required property int index
                            text: modelData
                            font.family: Theme.sans
                            font.pixelSize: Theme.small
                            color: index % 2 === 0 ? Theme.ink2 : Theme.ink
                            wrapMode: Text.WrapAnywhere
                            Layout.fillWidth: index % 2 === 1
                        }
                    }
                }
            }
        }

        // Bilan de l'analyse.
        Rectangle { Layout.fillWidth: true; Layout.bottomMargin: 12; Layout.preferredHeight: 1; color: Theme.line }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Icon {
                name: panel.doc.unsafeCount > 0 ? "shieldAlert" : "shieldCheck"
                size: 16
                color: panel.doc.unsafeCount > 0 ? Theme.warnIcon : Theme.accent
            }
            Label {
                horizontalAlignment: Text.AlignLeft
                Layout.fillWidth: true
                text: qsTr("Analyse terminée · %n fichier(s) sûr(s)", "", panel.doc.safeFileCount)
                font.family: Theme.sans
                font.pixelSize: Theme.caption
                color: Theme.ink2
                wrapMode: Text.Wrap
            }
        }
    }

    function properties() {
        if (!hasSelection)
            return []
        const out = [qsTr("Type"), d.kind || ""]
        if (d.isDir && d.files !== undefined)
            out.push(qsTr("Contenu"), qsTr("%n fichier(s)", "", d.files))
        if (d.size >= 0)
            out.push(qsTr("Taille"), Fmt.size(d.size))
        if (!d.isDir && d.compressed >= 0)
            out.push(qsTr("Compressé"), Fmt.size(d.compressed))
        if (d.modified && !isNaN(d.modified))
            out.push(qsTr("Modifié"), Fmt.dateTime(d.modified))
        if (d.linkTarget)
            out.push(qsTr("Cible du lien"), Fmt.isolate(d.linkTarget))
        if (d.encrypted)
            out.push(qsTr("Protection"), qsTr("Chiffré par mot de passe"))
        return out
    }
}
