import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Window {
    id: adminRoot
    width: 760
    height: 540
    visible: true
    title: qsTr("StockGame control panel")
    color: "#0F172A"

    function formatTime(sec) {
        let total = Math.max(0, sec);
        let h = Math.floor(total / 3600);
        let m = Math.floor((total % 3600) / 60);
        let s = total % 60;

        let mm = (m < 10 ? "0" : "") + m;
        let ss = (s < 10 ? "0" : "") + s;

        if (h > 0) {
            let hh = (h < 10 ? "0" : "") + h;
            return hh + ":" + mm + ":" + ss;
        }
        return mm + ":" + ss;
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 16

        Rectangle {
            Layout.fillWidth: true
            height: 64
            color: "#1E293B"
            radius: 8

            RowLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12

                ColumnLayout {
                    spacing: 2
                    Text {
                        text: "SERVER ENGINE ADMIN"
                        color: "#F8FAFC"
                        font.pixelSize: 16
                        font.bold: true
                    }
                    Text {
                        text: "Lobby port" + serverManager.lobbyPort
                        color: "#10B981"
                        font.pixelSize: 12
                        font.family: "Courier"
                    }
                }

                Item { Layout.fillWidth: true }

                Button {
                    text: "+ New server"
                    implicitHeight: 38
                    implicitWidth: 180
                    contentItem: Text {
                        text: parent.text
                        color: "#0F172A"
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: parent.hovered ? "#7DD3FC" : "#38BDF8"
                        radius: 6
                    }
                    onClicked: createServerDialog.open()
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#1E293B"
            radius: 8

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 10

                Text {
                    text: "ACTIVE SERVERS (" + serverManager.servers.length + ")"
                    color: "#94A3B8"
                    font.pixelSize: 13
                    font.bold: true
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: "#334155" }

                Text {
                    visible: serverManager.servers.length === 0
                    text: "No active servers"
                    color: "#64748B"
                    font.italic: true
                    Layout.alignment: Qt.AlignCenter
                    Layout.fillHeight: true
                }

                ListView {
                    visible: serverManager.servers.length > 0
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 10
                    model: serverManager.servers

                    delegate: Rectangle {
                        width: ListView.view.width
                        height: 68
                        color: "#0F172A"
                        radius: 6
                        border.color: "#334155"

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 12

                            Rectangle {
                                width: 82
                                height: 26
                                radius: 4
                                color: modelData.status === "RUNNING" ? "#064E3B" : "#78350F"
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.status
                                    color: modelData.status === "RUNNING" ? "#10B981" : "#FBBF24"
                                    font.pixelSize: 11
                                    font.bold: true
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 3
                                Text {
                                    text: modelData.name + "  (Port: " + modelData.port + ")"
                                    color: "#F8FAFC"
                                    font.pixelSize: 14
                                    font.bold: true
                                }
                                Text {
                                    text: "Symbols: " + modelData.symbolsText + "  •  Players: " + modelData.playerCount
                                    color: "#94A3B8"
                                    font.pixelSize: 11
                                }
                            }

                            Text {
                                text: formatTime(modelData.remainingSeconds)
                                color: "#38BDF8"
                                font.family: "Courier"
                                font.pixelSize: 16
                                font.bold: true
                            }

                            Button {
                                text: "Disconnect"
                                implicitWidth: 85
                                implicitHeight: 32
                                contentItem: Text {
                                    text: parent.text
                                    color: "white"
                                    font.bold: true
                                    font.pixelSize: 12
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    color: parent.hovered ? "#DC2626" : "#991B1B"
                                    radius: 4
                                }
                                onClicked: serverManager.stopServer(modelData.id)
                            }
                        }
                    }
                }
            }
        }
    }

    Dialog {
        id: createServerDialog
        title: "New Server"
        anchors.centerIn: parent
        width: 400
        modal: true

        background: Rectangle {
            color: "#1E293B"
            radius: 8
            border.color: "#475569"
        }

        header: Label {
            text: "Game configurations"
            color: "#F8FAFC"
            font.pixelSize: 16
            font.bold: true
            padding: 16
        }

        ColumnLayout {
            width: parent.width
            spacing: 12

            Text { text: "Szerver neve:"; color: "#94A3B8"; font.pixelSize: 12 }
            TextField {
                id: serverNameField
                Layout.fillWidth: true
                color: "white"
                background: Rectangle { color: "#0F172A"; radius: 4; border.color: "#334155" }
            }

            Text { text: "Server opens at:"; color: "#94A3B8"; font.pixelSize: 12 }
            ComboBox {
                id: startDelayBox
                Layout.fillWidth: true
                textRole: "label"
                valueRole: "seconds"
                model: [
                    { label: "Now", seconds: 0 },
                    { label: "15 minutes", seconds: 900 },
                    { label: "30 minutes", seconds: 1800 },
                    { label: "1 hour", seconds: 3600 }
                ]
            }

            Text { text: "Game duration:"; color: "#94A3B8"; font.pixelSize: 12 }
            ComboBox {
                id: durationBox
                Layout.fillWidth: true
                textRole: "label"
                valueRole: "seconds"
                currentIndex: 1
                model: [
                    { label: "2 minutes", seconds: 120 },
                    { label: "30 minutes", seconds: 1800 },
                    { label: "1 hour", seconds: 3600 },
                    { label: "3 hour", seconds: 10800 },
                    { label: "6 hour", seconds: 21600 },
                    { label: "12 hour", seconds: 43200 },
                    { label: "24 hour", seconds: 86400 }
                ]
            }

            Text { text: "Number of symbols:"; color: "#94A3B8"; font.pixelSize: 12 }
            SpinBox {
                id: symbolCountSpin
                from: 1
                to: 8
                value: 3
            }
        }

        footer: DialogButtonBox {
            background: Rectangle { color: "transparent" }

            Button {
                text: "Cancel"
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
            Button {
                text: "Create and start"
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }

        onAccepted: {
            serverManager.createServer(
                serverNameField.text,
                startDelayBox.currentValue,
                durationBox.currentValue,
                symbolCountSpin.value
            );
            serverNameField.text = "";
        }
    }
}