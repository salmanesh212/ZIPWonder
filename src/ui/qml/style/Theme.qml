// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Tokens Signal pour QML (design/DESIGN_TOKENS.md). Les couleurs viennent de Palette, qui lit
// design/tokens/signal.colors.json : aucune couleur n'est écrite en dur dans l'interface.
pragma Singleton
import QtQuick
import ZipWonder.Ui

QtObject {
    id: theme

    // Couleurs (raccourcis vers la palette du thème courant).
    readonly property color bg: Palette.c["bg"]
    readonly property color surface: Palette.c["surface"]
    readonly property color sunken: Palette.c["surface-sunken"]
    readonly property color scrim: Palette.c["overlay-scrim"]
    readonly property color line: Palette.c["line"]
    readonly property color lineStrong: Palette.c["line-strong"]
    readonly property color controlBorder: Palette.c["control-border"]
    readonly property color ink: Palette.c["ink"]
    readonly property color ink2: Palette.c["ink-2"]
    readonly property color muted: Palette.c["muted"]
    readonly property color primary: Palette.c["primary"]
    readonly property color textOnPrimary: Palette.c["on-primary"]
    readonly property color accent: Palette.c["accent"]
    readonly property color accentHover: Palette.c["accent-hover"]
    readonly property color accentPress: Palette.c["accent-press"]
    readonly property color textOnAccent: Palette.c["on-accent"]
    readonly property color accentTint: Palette.c["accent-tint"]
    readonly property color accentInk: Palette.c["accent-ink"]
    readonly property color warnTint: Palette.c["warn-tint"]
    readonly property color warnInk: Palette.c["warn-ink"]
    readonly property color warnLine: Palette.c["warn-line"]
    readonly property color warnIcon: Palette.c["warn-icon"]
    readonly property color danger: Palette.c["danger"]
    readonly property color dangerTint: Palette.c["danger-tint"]
    readonly property color focus: Palette.c["focus"]
    readonly property bool dark: Palette.dark

    // Typographie. La taille suit le réglage « Taille du texte » (100 à 130 %).
    property real textScale: 1.0
    readonly property string sans: Language.sansFamily
    readonly property string mono: Language.monoFamily
    readonly property real lineFactor: Language.rtl ? 1.1 : 1.0  // l'arabe respire davantage
    function px(v) { return Math.round(v * textScale) }
    readonly property int display: px(34)
    readonly property int title1: px(32)
    readonly property int title2: px(20)
    readonly property int title3: px(17)
    readonly property int body: px(14)
    readonly property int small: px(13)
    readonly property int caption: px(12)
    readonly property int monoSize: px(12)
    readonly property int numericXl: px(40)

    // Espacements (grille de 4 px) et rayons.
    readonly property int s1: 4
    readonly property int s2: 8
    readonly property int s3: 12
    readonly property int s4: 16
    readonly property int s5: 20
    readonly property int s6: 24
    readonly property int s8: 32
    readonly property int s10: 40
    readonly property int s12: 48
    readonly property int s16: 64
    readonly property int rXs: 4
    readonly property int rSm: 6
    readonly property int rMd: 8
    readonly property int rLg: 12
    readonly property int rXl: 14

    // Hauteurs de contrôles.
    readonly property int hCompact: Math.max(32, px(32))
    readonly property int hDefault: Math.max(36, px(36))
    readonly property int hLarge: Math.max(44, px(44))
    readonly property int rowHeight: Math.max(36, px(36))

    // Mouvement. « Réduire les animations » remplace les déplacements par des fondus courts.
    property bool reducedMotion: false
    readonly property int fast: 120
    readonly property int base: reducedMotion ? 120 : 200
    readonly property int slow: reducedMotion ? 120 : 320
    readonly property int easeOut: Easing.OutQuart
    readonly property int easeInOut: Easing.InOutCubic
}
