import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebSockets

ColumnLayout {
    id: root
    spacing: 20

    property string lobbyUrl: "ws://localhost:12345"
    property int socketStatus: WebSocket.Closed
    property var serverModel

    signal reconnectRequested()
    signal joinServerRequested(var serverItem)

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

    Rectangle {
        Layout.fillWidth: true
        Layout.maximumWidth: 900
        Layout.alignment: Qt.AlignHCenter
        height: 76
        color: "#1E293B"
        radius: 10

        RowLayout {
            anchors.fill: parent
            anchors.margins: 20
            spacing: 16

            ColumnLayout {
                spacing: 4
                Text {
                    text: "STOCKGAME LOBBY"
                    color: "#F8FAFC"
                    font.pixelSize: 20
                    font.bold: true
                }
                RowLayout {
                    spacing: 8
                    Rectangle {
                        width: 10
                        height: 10
                        radius: 5
                        color: root.socketStatus === WebSocket.Open ? "#10B981" : "#EF4444"
                    }
                    Text {
                        text: root.socketStatus === WebSocket.Open
                              ? "Connected to Lobby (" + root.lobbyUrl + ")"
                              : "Connecting to Lobby (" + root.lobbyUrl + ")..."
                        color: root.socketStatus === WebSocket.Open ? "#10B981" : "#94A3B8"
                        font.pixelSize: 12
                        font.family: "Courier"
                    }
                }
            }

            Item { Layout.fillWidth: true }

            Button {
                text: "Reconnect"
                implicitWidth: 110
                implicitHeight: 36
                contentItem: Text {
                    text: parent.text
                    color: "#F8FAFC"
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: parent.hovered ? "#475569" : "#334155"
                    radius: 6
                }
                onClicked: root.reconnectRequested()
            }
        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.maximumWidth: 900
        Layout.alignment: Qt.AlignHCenter
        color: "#1E293B"
        radius: 10

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 14

            Text {
                text: "AVAILABLE MATCHES (" + (root.serverModel ? root.serverModel.count : 0) + ")"
                color: "#94A3B8"
                font.pixelSize: 14
                font.bold: true
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: "#334155" }

            Text {
                visible: !root.serverModel || root.serverModel.count === 0
                text: "No active matches right now."
                color: "#64748B"
                font.italic: true
                font.pixelSize: 14
                Layout.alignment: Qt.AlignCenter
                Layout.fillHeight: true
            }

            ListView {
                visible: root.serverModel && root.serverModel.count > 0
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 12
                model: root.serverModel

                delegate: Rectangle {
                    width: ListView.view.width
                    height: 76
                    color: "#0F172A"
                    radius: 8
                    border.color: "#334155"

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 16

                        Rectangle {
                            width: 86
                            height: 28
                            radius: 4
                            color: model.status === "RUNNING" ? "#064E3B" : "#78350F"
                            Text {
                                anchors.centerIn: parent
                                text: model.status
                                color: model.status === "RUNNING" ? "#10B981" : "#FBBF24"
                                font.pixelSize: 11
                                font.bold: true
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Text {
                                text: model.name
                                color: "#F8FAFC"
                                font.pixelSize: 16
                                font.bold: true
                            }
                            Text {
                                text: "Symbols: " + model.symbols + "  •  Players: " + model.playerCount + "  •  Port: " + model.port
                                color: "#94A3B8"
                                font.pixelSize: 12
                            }
                        }

                        ColumnLayout {
                            spacing: 2
                            Text {
                                text: model.status === "WAITING" ? "STARTS IN" : "TIME LEFT"
                                color: "#64748B"
                                font.pixelSize: 10
                                font.bold: true
                                Layout.alignment: Qt.AlignRight
                            }
                            Text {
                                text: root.formatTime(model.remainingSeconds)
                                color: "#38BDF8"
                                font.family: "Courier"
                                font.pixelSize: 18
                                font.bold: true
                                Layout.alignment: Qt.AlignRight
                            }
                        }

                        Button {
                            text: "Join Match"
                            implicitWidth: 120
                            implicitHeight: 40
                            contentItem: Text {
                                text: parent.text
                                color: "#0F172A"
                                font.bold: true
                                font.pixelSize: 13
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                color: parent.hovered ? "#7DD3FC" : "#38BDF8"
                                radius: 6
                            }
                            onClicked: root.joinServerRequested({
                                name: model.name,
                                port: model.port,
                                status: model.status,
                                remainingSeconds: model.remainingSeconds
                            })
                        }
                    }
                }
            }
        }
    }
}