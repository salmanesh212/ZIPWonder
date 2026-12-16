// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Anneau de focus clavier : 2 px, décalé de 2 px, jamais retiré (DESIGN_TOKENS §3).
import QtQuick

Rectangle {
    // Placé dans le fond (background) d'un contrôle : il couvre son parent et s'affiche quand
    // target a le focus clavier.
    // Type « var » : la cible peut être un contrôle (qui a visualFocus) ou un simple élément (jamais d'anneau).
    property var target: parent
    property int baseRadius: Theme.rMd
    anchors.fill: parent
    anchors.margins: -3
    radius: baseRadius + 3
    color: "transparent"
    border.width: 2
    border.color: Theme.focus
    visible: target && target.visualFocus === true
    z: 5
}
