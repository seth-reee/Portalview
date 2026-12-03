import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs as Dialogs

ApplicationWindow {
    id: root
    width: 1040; height: 650
    minimumWidth: 760; minimumHeight: 540
    visible: true
    title: "Portalview"
    color: theme.colors.panel
    font.pixelSize: 13
    palette.window: theme.colors.panel
    palette.windowText: theme.colors.foreground
    palette.base: theme.colors.background
    palette.alternateBase: theme.colors.alternateBase
    palette.text: theme.colors.foreground
    palette.button: theme.colors.button
    palette.buttonText: theme.colors.foreground
    palette.highlight: theme.colors.selection
    palette.highlightedText: theme.colors.selectionForeground
    palette.brightText: theme.colors.brightText
    palette.placeholderText: theme.colors.mutedForeground
    palette.light: theme.colors.light
    palette.midlight: theme.colors.midlight
    palette.mid: theme.colors.border
    palette.dark: theme.colors.dark
    palette.shadow: theme.colors.shadow
    palette.toolTipBase: theme.colors.background
    palette.toolTipText: theme.colors.foreground
    palette.link: theme.colors.accentText
    property string selectedId: ""
    onClosing: close => {
        if (tray.canHide) {
            close.accepted = false
            root.hide()
        }
    }
    function showMainMenu() {
        root.showNormal()
        root.raise()
        root.requestActivate()
    }
    Connections {
        target: tray
        function onOpenRequested() { root.showMainMenu() }
        function onConnectionRequested(id) {
            root.showMainMenu()
            root.selectedGroup = null
            search.clear()
            root.selectedId = id
            root.connectSelected()
        }
    }
    Connections {
        target: manager
        function onImportNeedsReview(entry) {
            root.showMainMenu()
            root.edit(entry)
            userField.forceActiveFocus()
        }
        function onSessionError(connectionName, errorMessage) {
            root.showMainMenu()
            sessionErrorDialog.connectionName = connectionName
            sessionErrorDialog.errorMessage = errorMessage
            sessionErrorDialog.open()
        }
    }
    Dialogs.FolderDialog {
        id: folderPicker
        title: "Select shared folder"
        onAccepted: sharedFolderField.text = manager.localPath(selectedFolder)
    }
    Dialogs.FileDialog {
        id: importPicker
        title: "Import connections"
        nameFilters: ["RDP and JSON files (*.rdp *.json)", "RDP files (*.rdp)", "JSON files (*.json)", "All files (*)"]
        onAccepted: manager.importFile(manager.localPath(selectedFile))
    }
    property var selectedGroup: null
    property var groupNames: [...new Set(manager.connections.map(e => e.group || "").filter(g => g.length > 0))].sort((a, b) => a.localeCompare(b))
    property var groupOptions: [{label: "All groups", value: null}, {label: "Ungrouped", value: ""}].concat(groupNames.map(g => ({label: g, value: g})))
    onGroupNamesChanged: {
        if (selectedGroup && !groupNames.includes(selectedGroup)) selectedGroup = null
    }
    property var selected: {
        for (let entry of manager.connections) if (entry.id === selectedId) return entry
        return null
    }
    function edit(entry) {
        editor.entryId = entry && entry.id ? entry.id : ""
        editor.errorMessage = ""
        nameField.text = entry && entry.name ? entry.name : ""
        groupField.editText = entry ? (entry.group || "") : (selectedGroup || "")
        hostField.text = entry && entry.host ? entry.host : ""
        userField.text = entry && entry.username ? entry.username : ""
        domainField.text = entry && entry.domain ? entry.domain : ""
        portField.value = entry && entry.port ? entry.port : 3389
        sharedFolderField.text = entry && entry.sharedFolder ? entry.sharedFolder : ""
        clipboard.checked = entry && entry.clipboard !== undefined ? !!entry.clipboard : true
        desktopScale.currentIndex = Math.max(0, desktopScale.values.indexOf(entry ? (entry.desktopScale || 0) : 0))
        fullscreen.checked = entry ? !!entry.fullscreen : false
        multimon.checked = entry ? !!entry.multimon : false
        captureShortcuts.checked = entry ? !!entry.captureShortcuts : false
        audioMode.currentIndex = Math.max(0, audioMode.values.indexOf(entry && entry.audioMode ? entry.audioMode : "none"))
        microphone.checked = entry ? !!entry.microphone : false
        performance.checked = entry ? !!entry.performanceMode : false
        trust.checked = entry ? !!entry.trustFirst : false
        editor.open(); nameField.forceActiveFocus()
    }
    function addHost(host, name) {
        root.showMainMenu()
        // Reuse an existing RDP connection without replacing its saved settings.
        const existing = manager.connections.find(e => e.host.toLowerCase() === host.toLowerCase() && e.port === 3389)
        if (existing) {
            root.edit(existing)
            return
        }
        root.edit(null)
        nameField.text = name || host
        hostField.text = host
        userField.forceActiveFocus()
    }
    function connectSelected() {
        if (!selected || selected.active) return
        passwordDialog.connectionId = selected.id
        passwordDialog.connectionName = selected.name
        passwordField.clear(); passwordDialog.open(); passwordField.forceActiveFocus()
    }
    component ActionButton: Button {
        id: control
        leftPadding: 12; rightPadding: 12; topPadding: 8; bottomPadding: 8
        palette.buttonText: control.down ? theme.colors.selectionForeground : (control.enabled ? theme.colors.foreground : theme.colors.disabledForeground)
        background: Rectangle {
            radius: 6
            color: control.down ? theme.colors.selection : theme.colors.button
            border.width: 1
            border.color: control.hovered || control.activeFocus ? theme.colors.accent : theme.colors.border
            opacity: control.enabled ? 1 : 0.5
        }
    }
    component EntryField: TextField {
        id: control
        padding: 9
        color: theme.colors.foreground
        placeholderTextColor: theme.colors.mutedForeground
        selectionColor: theme.colors.selection
        selectedTextColor: theme.colors.selectionForeground
        background: Rectangle {
            radius: 6; color: theme.colors.background
            border.width: 1
            border.color: control.activeFocus ? theme.colors.accent : theme.colors.border
        }
    }
    component GroupComboBox: ComboBox {
        id: control
        implicitHeight: 36
        leftPadding: 10; rightPadding: 30
        palette.button: theme.colors.button
        palette.base: theme.colors.background
        palette.text: theme.colors.foreground
        palette.buttonText: control.down && !control.editable ? theme.colors.selectionForeground : theme.colors.foreground
        palette.highlight: theme.colors.selection
        palette.highlightedText: theme.colors.selectionForeground
        palette.mid: theme.colors.border
        palette.dark: theme.colors.dark
        background: Rectangle {
            radius: 6
            color: control.down && !control.editable ? theme.colors.selection : (control.editable ? theme.colors.background : theme.colors.button)
            border.width: 1
            border.color: control.hovered || control.activeFocus ? theme.colors.accent : theme.colors.border
        }
        indicator: Label {
            x: control.width - width - 10
            anchors.verticalCenter: parent.verticalCenter
            text: "⌄"; font.pixelSize: 18
            color: control.down && !control.editable ? theme.colors.selectionForeground : theme.colors.foreground
        }
        delegate: ItemDelegate {
            id: delegateItem
            required property int index
            width: control.width - 10
            height: 36
            text: control.textAt(index)
            highlighted: control.highlightedIndex === index
            readonly property bool isHighlighted: delegateItem.highlighted || delegateItem.hovered
            contentItem: Label {
                text: delegateItem.text
                color: delegateItem.isHighlighted ? theme.colors.selectionForeground : theme.colors.foreground
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                radius: 4
                color: delegateItem.isHighlighted ? theme.colors.selection : "transparent"
            }
        }
        popup: Popup {
            y: control.height + 4
            width: control.width
            padding: 5
            implicitHeight: Math.min(menuList.contentHeight + 10, 280)
            contentItem: ListView {
                id: menuList
                clip: true
                model: control.delegateModel
                currentIndex: control.highlightedIndex
                ScrollBar.vertical: ScrollBar {}
            }
            background: Rectangle {
                radius: 6
                color: theme.colors.background
                border.width: 1
                border.color: theme.colors.border
            }
        }
    }
    ColumnLayout {
        anchors.fill: parent; anchors.margins: 20; spacing: 12
        RowLayout {
            Image {
                objectName: "headerIcon"
                source: theme.iconSource
                sourceSize.width: 42; sourceSize.height: 42
                Layout.preferredWidth: 42; Layout.preferredHeight: 42
                fillMode: Image.PreserveAspectFit
            }
            Label { text: "Portalview"; font.pixelSize: 24; font.bold: true }
            Item { Layout.fillWidth: true }
            CheckBox {
                text: "System Tray Icon"
                checked: tray.enabled
                onToggled: tray.enabled = checked
                ToolTip.visible: hovered
                ToolTip.text: "Keep Portalview and its sessions running when the main window closes."
            }
            ActionButton { text: "About"; onClicked: about.open() }
        }
        Label { text: "Manage connections to your remote desktops." }
        RowLayout {
            EntryField { id: search; Layout.fillWidth: true; placeholderText: "Search connections…" }
            GroupComboBox {
                id: groupFilter
                objectName: "groupFilter"
                Layout.preferredWidth: 180
                model: root.groupOptions
                textRole: "label"
                currentIndex: root.groupOptions.findIndex(g => g.value === root.selectedGroup)
                onActivated: root.selectedGroup = root.groupOptions[index].value
                Accessible.name: "Filter by group"
            }
            ActionButton { text: "Import…"; onClicked: importPicker.open() }
            ActionButton { text: "Add connection"; onClicked: root.edit(null) }
        }
        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true
            color: theme.colors.background; radius: 6; border.width: 1; border.color: theme.colors.border
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 1; spacing: 0
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 39; color: theme.colors.button
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                        Label { text: "Name"; Layout.fillWidth: true; Layout.preferredWidth: 240 }
                        Label { text: "Group"; Layout.fillWidth: true; Layout.preferredWidth: 150 }
                        Label { text: "Host"; Layout.fillWidth: true; Layout.preferredWidth: 280 }
                        Label { text: "Username"; Layout.fillWidth: true; Layout.preferredWidth: 200 }
                        Label { text: "Session"; Layout.preferredWidth: 110 }
                    }
                    Rectangle {
                        anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                        height: 1; color: theme.colors.border; opacity: 0.45
                    }
                }
                ListView {
                    id: list
                    objectName: "connectionList"
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                    model: manager.connections.filter(e => (root.selectedGroup === null || (e.group || "") === root.selectedGroup) && (e.name + " " + e.host + " " + e.username + " " + (e.group || "")).toLowerCase().includes(search.text.toLowerCase()))
                    onModelChanged: {
                        if (!model.some(e => e.id === root.selectedId)) root.selectedId = ""
                    }
                    ScrollBar.vertical: ScrollBar {}
                    delegate: Rectangle {
                        id: rowDelegate
                        required property var modelData
                        required property int index
                        readonly property bool isSelected: root.selectedId === modelData.id
                        width: list.width; height: 46
                        color: isSelected ? theme.colors.selection : (index % 2 ? theme.colors.alternateBase : theme.colors.background)
                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                            Label { text: rowDelegate.modelData.name; color: rowDelegate.isSelected ? theme.colors.selectionForeground : theme.colors.foreground; elide: Text.ElideRight; Layout.fillWidth: true; Layout.preferredWidth: 240 }
                            Label { text: rowDelegate.modelData.group || "Ungrouped"; color: rowDelegate.isSelected ? theme.colors.selectionForeground : theme.colors.foreground; elide: Text.ElideRight; Layout.fillWidth: true; Layout.preferredWidth: 150 }
                            Label { text: rowDelegate.modelData.host + ":" + rowDelegate.modelData.port; color: rowDelegate.isSelected ? theme.colors.selectionForeground : theme.colors.foreground; elide: Text.ElideRight; Layout.fillWidth: true; Layout.preferredWidth: 280 }
                            Label { text: (rowDelegate.modelData.domain ? rowDelegate.modelData.domain + "\\" : "") + rowDelegate.modelData.username; color: rowDelegate.isSelected ? theme.colors.selectionForeground : theme.colors.foreground; elide: Text.ElideRight; Layout.fillWidth: true; Layout.preferredWidth: 200 }
                            Label { text: rowDelegate.modelData.active ? "Open" : "Closed"; font.bold: rowDelegate.modelData.active; color: rowDelegate.isSelected ? theme.colors.selectionForeground : (rowDelegate.modelData.active ? theme.colors.accentText : theme.colors.mutedForeground); Layout.preferredWidth: 110 }
                        }
                        MouseArea {
                            anchors.fill: parent
                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                            onClicked: mouse => {
                                root.selectedId = rowDelegate.modelData.id
                                if (mouse.button === Qt.RightButton) entryMenu.popup()
                            }
                            onDoubleClicked: mouse => {
                                if (mouse.button === Qt.LeftButton) {
                                    root.selectedId = rowDelegate.modelData.id
                                    root.connectSelected()
                                }
                            }
                        }
                    }
                    Label {
                        anchors.centerIn: parent
                        visible: list.count === 0
                        text: manager.connections.length ? "No matching connections." : "Add a connection to get started."
                        color: theme.colors.mutedForeground
                    }
                }
            }
        }
        RowLayout {
            Label { text: list.count + " / " + manager.connections.length + " connections"; color: theme.colors.mutedForeground }
            Item { Layout.fillWidth: true }
            ActionButton { text: "Edit"; enabled: !!root.selected; onClicked: root.edit(root.selected) }
            ActionButton { text: "Delete…"; enabled: !!root.selected && !root.selected.active; onClicked: deletion.open() }
            ActionButton { text: "Disconnect"; enabled: !!root.selected && root.selected.active; onClicked: manager.disconnectFrom(root.selectedId) }
            ActionButton { text: "Connect"; enabled: !!root.selected && !root.selected.active; onClicked: root.connectSelected() }
        }
        Label { text: manager.message || "Ready"; Layout.fillWidth: true; wrapMode: Text.Wrap; color: theme.colors.mutedForeground }
    }
    Menu {
        id: entryMenu
        objectName: "entryContextMenu"
        implicitWidth: 180
        padding: 5
        background: Rectangle {
            radius: 6; color: theme.colors.panel
            border.width: 1
            border.color: theme.colors.border
        }
        MenuItem {
            id: editMenuItem
            objectName: "editConnectionMenuItem"
            implicitWidth: 170
            implicitHeight: 36
            text: "Edit…"
            enabled: !!root.selected
            onTriggered: root.edit(root.selected)
            contentItem: Label {
                text: editMenuItem.text
                color: editMenuItem.highlighted ? theme.colors.selectionForeground : (editMenuItem.enabled ? theme.colors.foreground : theme.colors.disabledForeground)
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                radius: 4
                color: editMenuItem.highlighted ? theme.colors.selection : "transparent"
            }
        }
    }
    Dialog {
        id: editor
        property string entryId: ""
        property string errorMessage: ""
        objectName: "connectionEditor"
        anchors.centerIn: parent; implicitWidth: 480; modal: true
        height: Math.min(implicitHeight, root.height - 40)
        title: entryId ? "Edit connection" : "Add connection"
        onClosed: errorMessage = ""
        contentItem: ScrollView {
            implicitHeight: editorForm.implicitHeight
            contentWidth: availableWidth
            ColumnLayout {
                id: editorForm
                width: parent.width; spacing: 10
            Label { text: "Name" }
            EntryField { id: nameField; objectName: "nameField"; Layout.fillWidth: true; placeholderText: "Office workstation" }
            Label { text: "Group (optional)" }
            GroupComboBox {
                id: groupField
                objectName: "groupEditor"
                Layout.fillWidth: true
                editable: true
                model: root.groupNames
                currentIndex: -1
                onActivated: editText = currentText
                Accessible.name: "Group"
            }
            Label { text: "Choose a group or type a new name. Leave blank for Ungrouped."; Layout.fillWidth: true; wrapMode: Text.Wrap; color: theme.colors.mutedForeground }
            RowLayout {
                ColumnLayout { Layout.fillWidth: true; Label { text: "Host" } EntryField { id: hostField; objectName: "hostField"; Layout.fillWidth: true; placeholderText: "Hostname or IP address" } }
                ColumnLayout { Label { text: "Port" } SpinBox { id: portField; from: 1; to: 65535; value: 3389; editable: true } }
            }
            Label { text: "Username" }
            EntryField { id: userField; objectName: "userField"; Layout.fillWidth: true }
            Label { text: "Domain (optional)" }
            EntryField { id: domainField; Layout.fillWidth: true }
            Label { text: "Shared folder (optional)" }
            RowLayout {
                Layout.fillWidth: true
                EntryField { id: sharedFolderField; objectName: "sharedFolderField"; Layout.fillWidth: true; placeholderText: "Local folder path" }
                ActionButton { text: "Browse…"; onClicked: folderPicker.open() }
                ActionButton { text: "Clear"; enabled: sharedFolderField.text.length > 0; onClicked: sharedFolderField.clear() }
            }
            Label {
                text: "Shares a local folder as a network drive inside the remote session. Applies when you reconnect."
                Layout.fillWidth: true; wrapMode: Text.Wrap; color: theme.colors.mutedForeground
            }
            CheckBox { id: clipboard; text: "Share clipboard" }
            CheckBox { id: fullscreen; text: "Open fullscreen" }
            CheckBox { id: multimon; objectName: "multimonCheckBox"; text: "Use all monitors (fullscreen)" }
            Switch { id: captureShortcuts; objectName: "captureShortcutsToggle"; text: "Capture desktop shortcuts" }
            Label {
                text: "Off: desktop shortcuts such as Super+T stay local. Copy/paste and other shortcuts your desktop does not intercept still reach the remote app. Turn on to send desktop shortcuts to the remote session. Applies when you reconnect."
                Layout.fillWidth: true; wrapMode: Text.Wrap; color: theme.colors.mutedForeground
            }
            Label { text: "Audio redirection" }
            GroupComboBox {
                id: audioMode
                objectName: "audioModeSelector"
                Layout.fillWidth: true
                property var values: ["none", "local", "remote"]
                model: ["Do not play", "Play on this computer", "Play on remote computer"]
                Accessible.name: "Audio redirection"
            }
            Switch { id: microphone; objectName: "microphoneToggle"; text: "Redirect microphone" }
            Label {
                text: "Controls where remote audio plays and whether your local microphone is forwarded. Applies when you reconnect."
                Layout.fillWidth: true; wrapMode: Text.Wrap; color: theme.colors.mutedForeground
            }
            Label { text: "Desktop scaling" }
            GroupComboBox {
                id: desktopScale
                objectName: "desktopScaleSelector"
                Layout.fillWidth: true
                property var values: [0, 100, 125, 150, 175, 200, 250, 300, 400, 500]
                model: ["Automatic (FreeRDP default)", "100%", "125%", "150%", "175%", "200%", "250%", "300%", "400%", "500%"]
                Accessible.name: "Desktop scaling"
            }
            Label {
                text: "Increase text and control sizes on high-resolution displays; try 200%. Auto-resize stays enabled. Save and reconnect to apply; server support is required."
                Layout.fillWidth: true; wrapMode: Text.Wrap; color: theme.colors.mutedForeground
            }
            Switch { id: performance; text: "Performance mode" }
            Label {
                text: "Uses modem connection settings and 16-bit color; disables wallpaper, themes, font smoothing, composition, full window dragging and menu animations. Applies on the next connection."
                Layout.fillWidth: true; wrapMode: Text.Wrap; color: theme.colors.mutedForeground
            }
            CheckBox { id: trust; text: "Trust certificate on first connection" }
            Label { text: "When enabled, FreeRDP remembers the first certificate and rejects changes. Otherwise a trusted certificate is required."; Layout.fillWidth: true; wrapMode: Text.Wrap; color: theme.colors.mutedForeground }
            Label { objectName: "editorErrorLabel"; text: editor.errorMessage; visible: text.length > 0; Layout.fillWidth: true; wrapMode: Text.Wrap }
            RowLayout {
                Item { Layout.fillWidth: true }
                ActionButton { text: "Cancel"; onClicked: editor.close() }
                ActionButton {
                    text: "Save"
                    onClicked: {
                        if (manager.save({id: editor.entryId, name: nameField.text, group: groupField.editText, host: hostField.text, port: portField.value, username: userField.text, domain: domainField.text, sharedFolder: sharedFolderField.text, clipboard: clipboard.checked, fullscreen: fullscreen.checked, multimon: multimon.checked, captureShortcuts: captureShortcuts.checked, audioMode: audioMode.values[audioMode.currentIndex], microphone: microphone.checked, performanceMode: performance.checked, desktopScale: desktopScale.values[desktopScale.currentIndex], trustFirst: trust.checked})) {
                            editor.errorMessage = ""
                            editor.close()
                        } else {
                            editor.errorMessage = manager.message
                        }
                    }
                }
            }
        }
        }
    }
    Dialog {
        id: passwordDialog
        property string connectionId: ""
        property string connectionName: ""
        objectName: "passwordDialog"
        anchors.centerIn: parent; implicitWidth: 400; modal: true; title: "Connect to " + connectionName
        standardButtons: Dialog.Ok | Dialog.Cancel
        ColumnLayout {
            width: parent.width
            Label { text: "Password" }
            EntryField { id: passwordField; Layout.fillWidth: true; echoMode: TextInput.Password; onAccepted: passwordDialog.accept() }
            Label { text: "Passwords are used for this session only."; color: theme.colors.mutedForeground }
        }
        onAccepted: { manager.connectTo(connectionId, passwordField.text); passwordField.clear() }
        onRejected: passwordField.clear()
    }
    Dialog {
        id: deletion; anchors.centerIn: parent; implicitWidth: 400; modal: true; title: "Delete connection?"
        objectName: "deleteDialog"
        standardButtons: Dialog.Yes | Dialog.No
        contentItem: Label { wrapMode: Text.Wrap; text: "Delete “" + (root.selected ? root.selected.name : "") + "”?" }
        onAccepted: { if (manager.remove(root.selectedId)) root.selectedId = "" }
    }
    Dialog {
        id: about; anchors.centerIn: parent; implicitWidth: 580; height: 440; modal: true; title: "About Portalview"
        objectName: "aboutDialog"
        padding: 20
        contentItem: ColumnLayout {
            spacing: 10
            Image {
                objectName: "aboutIcon"
                source: theme.iconSource
                sourceSize.width: 72; sourceSize.height: 72
                Layout.preferredWidth: 72; Layout.preferredHeight: 72
                fillMode: Image.PreserveAspectFit
            }
            Label { text: "Portalview " + Qt.application.version; font.pixelSize: 23; font.bold: true }
            Label { text: "A remote desktop connection manager for Omarchy." }
            Label {
                text: "Created by seth-reee · <a href=\"https://github.com/seth-reee\">GitHub profile</a>"
                textFormat: Text.RichText
                linkColor: theme.colors.accentText
                onLinkActivated: link => Qt.openUrlExternally(link)
            }
            Label { text: "MIT License · Copyright © 2026 seth-reee" }
            ScrollView {
                Layout.fillWidth: true; Layout.fillHeight: true
                clip: true
                background: Rectangle {
                    color: theme.colors.background
                    border.width: 1
                    border.color: theme.colors.border; radius: 6
                }
                TextArea {
                    objectName: "aboutLicenseText"
                    text: manager.licenseText
                    readOnly: true; selectByMouse: true
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.Wrap
                    color: theme.colors.foreground
                    selectionColor: theme.colors.selection
                    selectedTextColor: theme.colors.selectionForeground
                    padding: 10
                    background: null
                }
            }
            RowLayout {
                Item { Layout.fillWidth: true }
                ActionButton { text: "Close"; onClicked: about.close() }
            }
        }
    }
    Dialog {
        id: sessionErrorDialog
        property string connectionName: ""
        property string errorMessage: ""
        objectName: "sessionErrorDialog"
        anchors.centerIn: parent; implicitWidth: 460; modal: true; padding: 20
        title: connectionName ? "Connection ended — " + connectionName : "Connection ended"
        contentItem: ColumnLayout {
            spacing: 12
            Label {
                objectName: "sessionErrorMessage"
                text: sessionErrorDialog.errorMessage
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                color: theme.colors.foreground
            }
            RowLayout {
                Item { Layout.fillWidth: true }
                ActionButton { text: "Close"; onClicked: sessionErrorDialog.close() }
            }
        }
    }
}
