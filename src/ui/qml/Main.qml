// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Fenêtre principale de ZipWonder : en-tête (marque, recherche Ctrl K, réglages), accueil ou
// archive ouverte, et les dialogues des opérations. Sous Windows (M8), l'en-tête prend la place de la
// barre de titre : les boutons réduire, agrandir et fermer restent ceux de Windows (dispositions
// d'ancrage au survol, accessibilité), seuls le titre et le fond du système disparaissent.
import QtCore
import QtQuick
import QtQuick.Shapes
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import ZipWonder.Ui

ApplicationWindow {
    id: window
    width: 1200
    height: 760
    minimumWidth: 560
    minimumHeight: 480
    visible: true
    title: doc.state === "empty" ? "ZipWonder" : doc.fileName + " — ZipWonder"
    color: Theme.bg
    font.family: Theme.sans

    LayoutMirroring.enabled: Language.rtl
    LayoutMirroring.childrenInherit: true

    // Barre de titre intégrée : seulement avec le vrai rendu Windows (pas en rendu hors écran des tests).
    readonly property bool integratedTitleBar: Qt.platform.pluginName === "windows"
    // Largeur des trois boutons de Windows 11 (3 × 46 px), toujours à droite, même en arabe.
    readonly property int captionReserve: integratedTitleBar ? 138 : 0
    flags: integratedTitleBar
           ? (Qt.Window | Qt.ExpandedClientAreaHint | Qt.NoTitleBarBackgroundHint | Qt.CustomizeWindowHint
              | Qt.WindowMinMaxButtonsHint | Qt.WindowCloseButtonHint | Qt.WindowSystemMenuHint)
           : Qt.Window

    property bool progressInBackground: false
    property string pendingDestination: ""
    property bool pendingCreatedFolder: false
    property int pendingConflicts: 0
    property alias toast: toast

    // Action venue de l'Explorateur (M8) : "compress", "extractHere", "extractTo" ; vide sinon.
    // La fenêtre se ferme d'elle-même quand l'action est finie sans rien à signaler.
    property string shellAction: ""
    property var shellQueue: []
    property bool shellWaitingForArchive: false

    ArchiveDocument {
        id: doc
        objectName: "doc"
        onOpened: (path) => RecentArchives.add(path, formatName, flaggedCount)
        onStateChanged: {
            if (!window.shellWaitingForArchive || (state !== "ready" && state !== "error"))
                return
            window.shellWaitingForArchive = false
            if (state === "ready")
                window.startShellExtract()
            else
                window.shellAction = ""  // l'écran d'erreur reste affiché, avec la cause et l'action possible
        }
    }
    Operation {
        id: op
        objectName: "op"
        onFinished: {
            window.progressInBackground = false
            if (op.kind === "create" && op.outcome === "success" && doc.state === "empty")
                draft.clear()
            // Depuis l'Explorateur, un succès sans rien à signaler (seulement des notes « ok ») ne
            // demande aucun clic de plus. Le moindre fichier renommé, ignoré ou en double affiche le bilan.
            if (window.shellAction !== "" && op.outcome === "success" && op.notes.every(n => n.tone === "ok")) {
                op.reset()
                window.continueShellTask()
                return
            }
            resultDialog.open()
        }
    }
    CreateDraft { id: draft; objectName: "draft" }

    Settings {
        id: prefs
        category: "display"
        property string theme: "system"
        property string language: ""
        property real textScale: 1.0
        property bool reducedMotion: false
    }
    Component.onCompleted: {
        Palette.mode = prefs.theme
        Language.code = prefs.language
        Theme.textScale = prefs.textScale
        Theme.reducedMotion = prefs.reducedMotion
        fitToScreen()
    }

    // Petit écran (vu dans Windows Sandbox, environ 1150 × 570) : la fenêtre de départ ne doit pas
    // dépasser la zone utilisable, barre des tâches exclue. Le rendu hors écran des tests garde 1200 × 760.
    function fitToScreen() {
        if (Qt.platform.pluginName === "offscreen" || Screen.desktopAvailableWidth <= 0)
            return
        const margin = 32
        width = Math.max(minimumWidth, Math.min(width, Screen.desktopAvailableWidth - margin))
        height = Math.max(minimumHeight, Math.min(height, Screen.desktopAvailableHeight - margin))
        x = Screen.virtualX + Math.max(0, (Screen.desktopAvailableWidth - width) / 2)
        y = Screen.virtualY + Math.max(0, (Screen.desktopAvailableHeight - height) / 2)
    }

    // ------------------------------------------------------------ actions
    function openPath(path) {
        const kind = Formats.classify(path)
        if (kind === "unsupported") {
            toast.show(qsTr("Ce format n'est pas pris en charge dans cette version. Formats disponibles : %1.").arg(Formats.supportedList), "warn")
            return
        }
        doc.open(path)
    }
    // Menu contextuel de l'Explorateur (appelé par main.cpp, voir launch_request.h).
    function runShellTask(action, paths) {
        if (paths.length === 0)
            return
        if (action === "open") {
            openPath(paths[0])
            return
        }
        window.shellAction = action
        if (action === "compress") {
            startCompress(paths, false)
            return
        }
        window.shellQueue = paths.slice()
        nextShellExtract()
    }
    function continueShellTask() {
        if (window.shellAction === "extractHere" || window.shellAction === "extractTo")
            nextShellExtract()
        else if (window.shellAction !== "")
            Qt.quit()
    }
    function nextShellExtract() {
        const queue = window.shellQueue.slice()
        if (queue.length === 0) {
            Qt.quit()
            return
        }
        const path = queue.shift()
        window.shellQueue = queue
        if (Formats.classify(path) !== "supported" || Desktop.isDirectory(path)) {
            window.shellAction = ""  // on s'arrête : le message reste visible
            toast.show(qsTr("Ce format n'est pas pris en charge dans cette version. Formats disponibles : %1.").arg(Formats.supportedList), "warn")
            return
        }
        window.shellWaitingForArchive = true
        doc.open(path)
    }
    function startShellExtract() {
        const parent = Desktop.parentFolder(doc.path)
        const here = window.shellAction === "extractHere"
        const destination = here ? parent : parent + "/" + Desktop.freeFolderName(parent, Desktop.archiveBaseName(doc.path))
        window.pendingDestination = destination
        window.pendingCreatedFolder = !here
        window.pendingConflicts = here ? doc.countConflicts(parent) : 0
        if (doc.unsafeCount > 0) {
            unsafeDialog.destination = destination
            unsafeDialog.open()
        } else {
            window.runExtract(destination, !here, window.pendingConflicts, "cancel")
        }
    }
    function chooseArchive() { openDialog.open() }
    function compressFiles() { filesDialog.adding = false; filesDialog.open() }
    function compressFolder() { folderForCreate.adding = false; folderForCreate.open() }
    function startCompress(urls, adding) {
        if (adding)
            draft.addInputs(urls)
        else
            draft.setInputs(urls)
        if (!createDialog.opened)
            createDialog.open()
    }
    function routeDrop(urls, preferExtract) {
        if (op.busy) {
            toast.show(qsTr("Une opération est déjà en cours. Attendez la fin ou annulez-la."))
            return
        }
        if (urls.length === 1) {
            const path = Desktop.toLocal(urls[0])
            const kind = Formats.classify(path)
            if (kind === "supported" && !Desktop.isDirectory(path)) {
                doc.open(path)
                return
            }
            if (kind === "unsupported") {
                toast.show(qsTr("Ce format n'est pas pris en charge dans cette version. Formats disponibles : %1.").arg(Formats.supportedList), "warn")
                return
            }
            if (preferExtract) {
                toast.show(qsTr("Ce fichier n'est pas une archive que ZipWonder sait ouvrir. Déposez-le sur « Compresser » pour en faire une archive."))
                return
            }
        }
        startCompress(urls, false)
    }
    function extract() {
        if (!doc.canExtract || op.busy)
            return
        extractDialog.prepare()
        extractDialog.open()
    }
    function runExtract(destination, createdFolder, conflicts, policy) {
        if (createdFolder && !Desktop.makeFolder(destination)) {
            toast.show(qsTr("Impossible de créer le dossier de destination. Choisissez un autre emplacement."), "warn")
            return
        }
        window.progressInBackground = false
        op.startExtract(doc.path, destination, policy, conflicts, createdFolder)
    }
    function test() {
        if (doc.canTest && !op.busy) {
            window.progressInBackground = false
            op.startTest(doc.path, doc.totalSize)
        }
    }
    function runCreate() {
        window.progressInBackground = false
        op.startCreate(draft.inputs, draft.outputPath, draft.formatKey, draft.level)
    }

    readonly property var commandList: [
        { id: "open", label: qsTr("Ouvrir une archive…"), hint: "Ctrl O", icon: "openFolder" },
        { id: "compressFiles", label: qsTr("Compresser des fichiers…"), hint: "Ctrl N", icon: "compress" },
        { id: "compressFolder", label: qsTr("Compresser un dossier…"), hint: "Ctrl Maj N", icon: "folder" },
        { id: "extract", label: qsTr("Extraire l'archive…"), hint: "Ctrl E", icon: "extract", enabled: doc.canExtract && !op.busy },
        { id: "test", label: qsTr("Tester l'archive"), hint: "Ctrl T", icon: "test", enabled: doc.canTest && !op.busy },
        { id: "flagged", label: qsTr("Voir les éléments à vérifier"), hint: "", icon: "shieldAlert", enabled: doc.flaggedCount > 0 },
        { id: "close", label: qsTr("Fermer l'archive"), hint: "Ctrl W", icon: "close", enabled: doc.state !== "empty" },
        { id: "theme", label: Palette.dark ? qsTr("Passer au thème clair") : qsTr("Passer au thème sombre"), hint: "", icon: Palette.dark ? "sun" : "moon" },
        { id: "settings", label: qsTr("Réglages (thème, langue, taille du texte)"), hint: "Ctrl ,", icon: "settings" }
    ]
    function runCommand(id) {
        switch (id) {
        case "open": chooseArchive(); break
        case "compressFiles": compressFiles(); break
        case "compressFolder": compressFolder(); break
        case "extract": extract(); break
        case "test": test(); break
        case "flagged": doc.showFlagged(); break
        case "close": doc.close(); break
        case "theme": setTheme(Palette.dark ? "light" : "dark"); break
        case "settings": settings.open(); break
        }
    }
    function setTheme(mode) { Palette.mode = mode; prefs.theme = mode }

    Shortcut { sequence: "Ctrl+K"; onActivated: commandPalette.open() }
    Shortcut { sequences: [StandardKey.Open]; onActivated: window.chooseArchive() }
    Shortcut { sequences: [StandardKey.New]; onActivated: window.compressFiles() }
    Shortcut { sequence: "Ctrl+Shift+N"; onActivated: window.compressFolder() }
    Shortcut { sequence: "Ctrl+E"; onActivated: window.extract() }
    Shortcut { sequence: "Ctrl+T"; onActivated: window.test() }
    Shortcut { sequence: "Ctrl+W"; enabled: doc.state !== "empty" && !op.busy; onActivated: doc.close() }
    Shortcut { sequence: "Ctrl+,"; onActivated: settings.open() }

    // ------------------------------------------------------------ en-tête
    header: Rectangle {
        implicitHeight: 56
        color: Theme.surface
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
        // Le fond de l'en-tête sert de barre de titre : glisser déplace la fenêtre, double-clic l'agrandit.
        // Ces gestes ne prennent jamais la main sur un bouton de l'en-tête.
        DragHandler {
            enabled: window.integratedTitleBar
            target: null
            grabPermissions: PointerHandler.ApprovesTakeOverByAnything
            onActiveChanged: if (active) window.startSystemMove()
        }
        TapHandler {
            enabled: window.integratedTitleBar
            gesturePolicy: TapHandler.DragThreshold
            grabPermissions: PointerHandler.ApprovesTakeOverByAnything
            onDoubleTapped: window.visibility === Window.Maximized ? window.showNormal() : window.showMaximized()
        }
        RowLayout {
            anchors.fill: parent
            // Les marges sont inversées par la mise en miroir de l'arabe ; la réserve des boutons de
            // Windows, elle, reste du côté droit de l'écran.
            anchors.leftMargin: 16 + (Language.rtl ? window.captionReserve : 0)
            anchors.rightMargin: 12 + (Language.rtl ? 0 : window.captionReserve)
            spacing: 12
            AbstractButton {
                id: brand
                Layout.preferredWidth: brandRow.implicitWidth
                Layout.fillHeight: true
                focusPolicy: Qt.TabFocus
                enabled: doc.state !== "empty" && !op.busy
                Accessible.name: qsTr("Accueil")
                onClicked: doc.close()
                contentItem: RowLayout {
                    id: brandRow
                    spacing: 10
                    Image {
                        source: Theme.dark ? "qrc:/zipwonder/brand/zipwonder-mark-on-dark.svg" : "qrc:/zipwonder/brand/zipwonder-mark.svg"
                        sourceSize: Qt.size(28, 28)
                        Accessible.ignored: true
                    }
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        text: "ZipWonder"
                        font.family: "IBM Plex Sans"
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                        color: Theme.ink
                        visible: window.width > 640
                    }
                }
                background: FocusRing { target: brand }
            }
            Item { Layout.fillWidth: true; Layout.minimumWidth: 8 }
            AbstractButton {
                id: searchBox
                Layout.preferredWidth: Math.min(520, window.width - 360 - window.captionReserve)
                Layout.minimumWidth: 160
                Layout.preferredHeight: 36
                hoverEnabled: true
                focusPolicy: Qt.StrongFocus
                Accessible.name: qsTr("Rechercher une action ou un fichier (Ctrl K)")
                onClicked: commandPalette.open()
                background: Rectangle {
                    radius: Theme.rMd
                    color: searchBox.hovered ? Theme.sunken : Theme.bg
                    border.width: 1
                    border.color: Theme.line
                    FocusRing { target: searchBox }
                }
                contentItem: RowLayout {
                    spacing: 10
                    Icon { name: "search"; size: 16; color: Theme.muted; Layout.leftMargin: 12 }
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        Layout.fillWidth: true
                        text: doc.state === "ready" ? qsTr("Rechercher dans %1…").arg(doc.fileName) : qsTr("Rechercher une action, un fichier…")
                        font.family: Theme.sans
                        font.pixelSize: Theme.small
                        color: Theme.muted
                        elide: Text.ElideRight
                    }
                    KeyHint { keys: "Ctrl K"; Layout.rightMargin: 8 }
                }
            }
            Item { Layout.fillWidth: true; Layout.minimumWidth: 8 }
            // Opération qui continue en arrière-plan.
            AbstractButton {
                id: backgroundChip
                visible: op.busy && window.progressInBackground
                Layout.preferredHeight: 32
                Layout.preferredWidth: chipRow.implicitWidth + 24
                hoverEnabled: true
                Accessible.name: qsTr("Afficher la progression")
                onClicked: window.progressInBackground = false
                background: Rectangle { radius: 16; color: backgroundChip.hovered ? Theme.line : Theme.sunken; FocusRing { target: backgroundChip } }
                contentItem: RowLayout {
                    id: chipRow
                    spacing: 8
                    Item {
                        Layout.leftMargin: 12
                        implicitWidth: 14
                        implicitHeight: 14
                        // Anneau de progression : fond gris, arc vert-bleu proportionnel à l'avancement.
                        Shape {
                            anchors.fill: parent
                            preferredRendererType: Shape.CurveRenderer
                            ShapePath {
                                strokeColor: Theme.line; strokeWidth: 2; fillColor: "transparent"
                                PathAngleArc { centerX: 7; centerY: 7; radiusX: 6; radiusY: 6; startAngle: 0; sweepAngle: 360 }
                            }
                            ShapePath {
                                strokeColor: Theme.accent; strokeWidth: 2; fillColor: "transparent"; capStyle: ShapePath.RoundCap
                                PathAngleArc {
                                    centerX: 7; centerY: 7; radiusX: 6; radiusY: 6; startAngle: -90
                                    sweepAngle: 360 * Math.max(0, Math.min(1, op.fraction))
                                }
                            }
                        }
                    }
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        text: (op.kind === "create" ? qsTr("Compression") : op.kind === "test" ? qsTr("Vérification") : qsTr("Extraction"))
                              + (op.fraction >= 0 ? " · " + Fmt.percent(op.fraction) : "")
                        font.family: Theme.sans
                        font.pixelSize: Theme.caption
                        font.weight: Font.DemiBold
                        color: Theme.ink
                    }
                }
            }
            IconButton {
                iconName: Theme.dark ? "sun" : "moon"
                label: Theme.dark ? qsTr("Thème clair") : qsTr("Thème sombre")
                onClicked: window.setTheme(Theme.dark ? "light" : "dark")
            }
            IconButton {
                iconName: "settings"
                label: qsTr("Réglages")
                onClicked: settings.open()
            }
        }
    }

    // ------------------------------------------------------------ contenu
    StackLayout {
        anchors.fill: parent
        currentIndex: doc.state === "empty" ? 0 : 1
        HomeScreen {
            onCompressFiles: window.compressFiles()
            onCompressFolder: window.compressFolder()
            onOpenArchive: window.chooseArchive()
            onOpenRecent: (path) => window.openPath(path)
            onDroppedForCompress: (urls) => window.startCompress(urls, false)
            onDroppedForExtract: (urls) => window.routeDrop(urls, true)
        }
        ArchiveScreen {
            id: archiveScreen
            doc: doc
            operationBusy: op.busy
            onExtractRequested: window.extract()
            onTestRequested: window.test()
            onChooseAnother: window.chooseArchive()
        }
    }

    // Dépôt n'importe où dans la fenêtre (en dehors des deux zones de l'accueil).
    DropArea {
        anchors.fill: parent
        z: -1
        keys: ["text/uri-list"]
        onDropped: (drop) => { window.routeDrop(drop.urls, false); drop.accept() }
    }

    Toast { id: toast }

    // ------------------------------------------------------------ dialogues système
    FileDialog {
        id: openDialog
        title: qsTr("Ouvrir une archive")
        nameFilters: Formats.openFilters
        currentFolder: Desktop.toUrl(Desktop.documentsFolder())
        onAccepted: window.openPath(Desktop.toLocal(selectedFile))
    }
    FileDialog {
        id: filesDialog
        property bool adding: false
        title: qsTr("Choisir les fichiers à compresser")
        fileMode: FileDialog.OpenFiles
        onAccepted: window.startCompress(selectedFiles, adding)
    }
    FolderDialog {
        id: folderForCreate
        property bool adding: false
        title: qsTr("Choisir le dossier à compresser")
        onAccepted: window.startCompress([selectedFolder], adding)
    }
    FolderDialog {
        id: createDestination
        title: qsTr("Enregistrer l'archive dans")
        onAccepted: draft.folder = Desktop.toLocal(selectedFolder)
    }
    FolderDialog {
        id: extractDestination
        title: qsTr("Extraire dans")
        onAccepted: extractDialog.folder = Desktop.toLocal(selectedFolder)
    }

    // ------------------------------------------------------------ dialogues ZipWonder
    ExtractDialog {
        id: extractDialog
        objectName: "extractDialog"
        doc: doc
        onChooseFolder: { extractDestination.currentFolder = Desktop.toUrl(folder); extractDestination.open() }
        onConfirmed: (destination, createdFolder, conflicts) => {
            window.pendingDestination = destination
            window.pendingCreatedFolder = createdFolder
            window.pendingConflicts = conflicts
            if (doc.unsafeCount > 0) {
                unsafeDialog.destination = destination
                unsafeDialog.open()
            } else {
                window.runExtract(destination, createdFolder, conflicts, "cancel")
            }
        }
    }
    UnsafeDialog {
        id: unsafeDialog
        objectName: "unsafeDialog"
        doc: doc
        onDecided: (policy) => window.runExtract(window.pendingDestination, window.pendingCreatedFolder, window.pendingConflicts, policy)
        // « Annuler » depuis l'Explorateur : cette archive est laissée de côté, on passe à la suivante.
        onClosed: Qt.callLater(() => { if (window.shellAction !== "" && !op.busy && op.state === "idle") window.continueShellTask() })
    }
    CreateDialog {
        id: createDialog
        objectName: "createDialog"
        draft: draft
        onAddFiles: { filesDialog.adding = true; filesDialog.open() }
        onAddFolder: { folderForCreate.adding = true; folderForCreate.open() }
        onChooseFolder: { createDestination.currentFolder = Desktop.toUrl(draft.folder); createDestination.open() }
        onConfirmed: window.runCreate()
        // « Annuler » sur une compression demandée depuis l'Explorateur : on referme ZipWonder.
        onClosed: Qt.callLater(() => { if (window.shellAction === "compress" && !op.busy && op.state === "idle") Qt.quit() })
    }
    ProgressDialog {
        id: progressDialog
        objectName: "progressDialog"
        op: op
        visible: op.busy && op.state !== "conflict" && !window.progressInBackground
        onSendToBackground: window.progressInBackground = true
    }
    ConflictDialog {
        id: conflictDialog
        objectName: "conflictDialog"
        op: op
        visible: op.state === "conflict"
    }
    ResultDialog {
        id: resultDialog
        objectName: "resultDialog"
        op: op
        onClosed: {
            op.reset()
            if (window.shellAction !== "")
                window.continueShellTask()
        }
    }
    CommandPalette {
        id: commandPalette
        objectName: "commandPalette"
        actions: window.commandList
        doc: doc
        onRun: (id) => window.runCommand(id)
        onReveal: (key) => doc.reveal(key)
    }
    SettingsPopup {
        id: settings
        objectName: "settings"
        onThemePicked: (mode) => window.setTheme(mode)
        onLanguagePicked: (code) => { Language.code = code; prefs.language = code }
        onScalePicked: (scale) => { Theme.textScale = scale; prefs.textScale = scale }
        onMotionPicked: (reduced) => { Theme.reducedMotion = reduced; prefs.reducedMotion = reduced }
    }
}
