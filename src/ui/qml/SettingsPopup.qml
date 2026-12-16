// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Réglages d'affichage : thème, langue, taille du texte, animations. Appliqués tout de suite.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ZipWonder.Ui

ZwDialog {
    id: dlg
    property string themeMode: Palette.mode
    signal themePicked(string mode)
    signal languagePicked(string code)
    signal scalePicked(real scale)
    signal motionPicked(bool reduced)

    title: qsTr("Réglages")
    dialogWidth: 520
    showFooter: false

    Label { horizontalAlignment: Text.AlignLeft; text: qsTr("Thème"); font.family: Theme.sans; font.pixelSize: Theme.caption; font.weight: Font.DemiBold; color: Theme.ink2 }
    Segmented {
        Layout.fillWidth: true
        Layout.topMargin: -8
        model: [{ key: "system", label: qsTr("Système") }, { key: "light", label: qsTr("Clair") }, { key: "dark", label: qsTr("Sombre") }]
        current: Palette.mode
        onPicked: (key) => dlg.themePicked(key)
    }

    Label { horizontalAlignment: Text.AlignLeft; text: qsTr("Langue"); font.family: Theme.sans; font.pixelSize: Theme.caption; font.weight: Font.DemiBold; color: Theme.ink2 }
    Segmented {
        Layout.fillWidth: true
        Layout.topMargin: -8
        model: Language.available.map(l => ({ key: l.code, label: l.name }))
        current: Language.code
        onPicked: (key) => dlg.languagePicked(key)
    }

    Label { horizontalAlignment: Text.AlignLeft; text: qsTr("Taille du texte"); font.family: Theme.sans; font.pixelSize: Theme.caption; font.weight: Font.DemiBold; color: Theme.ink2 }
    Segmented {
        Layout.fillWidth: true
        Layout.topMargin: -8
        model: [{ key: "1", label: "100 %" }, { key: "1.15", label: "115 %" }, { key: "1.3", label: "130 %" }]
        current: String(Math.round(Theme.textScale * 100) / 100)
        onPicked: (key) => dlg.scalePicked(Number(key))
    }

    ZwCheckBox {
        Layout.fillWidth: true
        Layout.bottomMargin: 8
        text: qsTr("Réduire les animations")
        checked: Theme.reducedMotion
        onToggled: dlg.motionPicked(checked)
    }
}
