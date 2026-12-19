import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property var matchResults: ({})
    property string fallbackServerName: ""

    signal returnToLobbyRequested()

    Rectangle {
        anchors.centerIn: parent
        width: 480
        height: resultsLayout.implicitHeight + 64
        color: "#1E293B"
        radius: 12
        border.color: (root.matchResults.rank || 0) === 1 ? "#FBBF24" : "#38BDF8"
        border.width: 2

        ColumnLayout {
            id: resultsLayout
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 32
            spacing: 20

            ColumnLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 4

                Text {
                    text: "MATCH FINISHED"
                    color: "#94A3B8"
                    font.pixelSize: 13
                    font.bold: true
                    Layout.alignment: Qt.AlignHCenter
                }

                Text {
                    text: root.matchResults.serverName || root.fallbackServerName
                    color: "#F8FAFC"
                    font.pixelSize: 22
                    font.bold: true
                    Layout.alignment: Qt.AlignHCenter
                }
            }

            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                width: 180
                height: 84
                radius: 10
                color: "#0F172A"
                border.color: (root.matchResults.rank || 0) === 1 ? "#FBBF24" : "#334155"

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 2

                    Text {
                        text: "#" + (root.matchResults.rank || "-")
                        color: (root.matchResults.rank || 0) === 1 ? "#FBBF24" : "#38BDF8"
                        font.pixelSize: 34
                        font.bold: true
                        font.family: "Courier"
                        Layout.alignment: Qt.AlignHCenter
                    }

                    Text {
                        text: "of " + (root.matchResults.totalPlayers || 1) + " Players"
                        color: "#94A3B8"
                        font.pixelSize: 12
                        Layout.alignment: Qt.AlignHCenter
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                height: statsCol.implicitHeight + 24
                color: "#0F172A"
                radius: 8
                border.color: "#334155"

                ColumnLayout {
                    id: statsCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 14
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true

                        Text {
                            text: "Final Net Worth"
                            color: "#94A3B8"
                            font.pixelSize: 14
                        }

                        Item { Layout.fillWidth: true }

                        Text {
                            property double finalVal: root.matchResults.finalScore || 0.0
                            text: "$" + finalVal.toLocaleString(Qt.locale(), 'f', 2)
                            color: finalVal >= 1000.0 ? "#10B981" : "#EF4444"
                            font.pixelSize: 18
                            font.bold: true
                            font.family: "Courier"
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: "#1E293B" }

                    RowLayout {
                        Layout.fillWidth: true

                        Text {
                            text: "Favourite Symbol"
                            color: "#94A3B8"
                            font.pixelSize: 13
                        }

                        Item { Layout.fillWidth: true }

                        Text {
                            text: root.matchResults.favouriteSymbol || "None"
                            color: "#38BDF8"
                            font.pixelSize: 15
                            font.bold: true
                            font.family: "Courier"
                        }
                    }
                }
            }

            Button {
                Layout.fillWidth: true
                implicitHeight: 44
                text: "Return to Main Menu"

                contentItem: Text {
                    text: parent.text
                    color: "#0F172A"
                    font.pixelSize: 14
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    color: parent.hovered ? "#7DD3FC" : "#38BDF8"
                    radius: 6
                }

                onClicked: root.returnToLobbyRequested()
            }
        }
    }
}