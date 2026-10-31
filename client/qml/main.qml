import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebSockets

Window {
    width: 1024
    height: 768
    visible: true
    title: qsTr("StockGame Terminal - Alpha")
    color: "#0F172A"

    property double lastPrice: 50.0

    ListModel { id: asksModel }
    ListModel { id: bidsModel }

    WebSocket {
        id: socket
        url: "ws://localhost:12345"
        active: true

        onStatusChanged:
            if (socket.status == WebSocket.Open){
                console.log("Sikeresen csaktlakoztatva a szerverhez");
            }else if (socket.status == WebSocket.Error) {
                console.log("Hiba csatlakozas kozben: " + socket.errorString);
            }

        onTextMessageReceived: function(message) {
            let data = JSON.parse(message);

            if (data.type === "TRADE_OCCURED") {
                lastPrice = data.price;
                console.log("KOTES TORTENT: " + data.quantity + " db @ " + data.price + "$");
            } else if (data.type === "ORDER_BOOK_UPDATE") {
                asksModel.clear();
                bidsModel.clear();

                for (let i = data.asks.length - 1; i >= 0; i--) {
                    asksModel.append({price: data.asks[i].price, volume: data.asks[i].volume});
                }

                for (let x = 0; x < data.bids.length; x++) {
                    bidsModel.append({price: data.bids[x].price, volume: data.bids[x].volume});
                }
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 20

        Rectangle {
            Layout.fillWidth: true
            height: 60
            color: "#1E293B"
            radius: 8

            Text {
                anchors.centerIn: parent
                text: "TECH: $" + lastPrice.toFixed(2)
                color: "#10B981"
                font.pixelSize: 24
                font.bold: true
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 20

            Rectangle {
                Layout.preferredWidth: 350
                Layout.fillHeight: true
                color: "#1E293B"
                radius: 8

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 10

                    Text {
                        text: "ORDER BOOK (TECH)"
                        color: "#94A3B8"
                        font.pixelSize: 14
                        font.bold: true
                        Layout.alignment: Qt.AlignHCenter
                        Layout.bottomMargin: 10
                    }

                    RowLayout {
                        Layout.fillHeight: true
                        Layout.bottomMargin: 5

                        Text {
                            text: "price"
                            color: "#64748B"
                            Layout.fillWidth: true
                        }

                        Text {
                            text: "qyt"
                            color: "#64748B"
                            Layout.alignment: Qt.AlignRight
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: asksModel
                        delegate: RowLayout {
                            width: ListView.view.width
                            height: 24
                            Text {
                                text: model.price.toFixed(2)
                                color: "#EF4444"
                                font.family: "Courier"
                                Layout.fillWidth: true
                            }
                            Text {
                                text: model.volume
                                color: "#F8FAFC"
                                font.family: "Courier"
                                Layout.alignment: Qt.AlignRight
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 2
                        color: "#334155"
                        Layout.topMargin: 5
                        Layout.bottomMargin: 5
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: bidsModel
                        delegate: RowLayout {
                            width: ListView.view.width
                            height: 24
                            Text {
                                text: model.price.toFixed(2)
                                color: "#10B981"
                                font.family: "Courier"
                                Layout.fillWidth: true
                            }
                            Text {
                                text: model.volume
                                color: "#F8FAFC"
                                font.family: "Courier"
                                Layout.alignment: Qt.AlignRight
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.preferredWidth: 300
                Layout.fillHeight: true
                color: "#1E293B"
                radius: 8

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 15

                    Text {
                        text: "ORDER ENTRY"
                        color: "#F8FAFC"
                        font.pixelSize: 18
                        font.bold: true
                    }

                    TextField {
                        id: quantityId
                        Layout.fillWidth: true
                        placeholderText: "Quantity (e.g. 10)"
                        color: "white"
                        background: Rectangle { color: "#334155"; radius: 4 }
                    }

                    TextField {
                        id: priceId
                        Layout.fillWidth: true
                        placeholderText: "Limit Price (e.g. 50.0)"
                        color: "white"
                        background: Rectangle { color: "#334155"; radius: 4 }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Button {
                            Layout.fillWidth: true
                            text: "BUY"
                            contentItem: Text { text: parent.text; color: "white"; horizontalAlignment: Text.AlignHCenter; font.bold: true }
                            background: Rectangle { color: "#10B981"; radius: 4 }
                            onClicked: {
                                let order = {
                                    action: "ORDER",
                                    side: "BUY",
                                    quantity: parseInt(quantityId.text),
                                    price: parseInt(priceId.text)
                                }
                                socket.sendTextMessage(JSON.stringify(order));
                            }
                        }

                        Button {
                            Layout.fillWidth: true
                            text: "SELL"
                            contentItem: Text { text: parent.text; color: "white"; horizontalAlignment: Text.AlignHCenter; font.bold: true }
                            background: Rectangle { color: "#EF4444"; radius: 4 }
                            onClicked: {
                                let order = {
                                    action: "ORDER",
                                    side: "SELL",
                                    quantity: parseInt(quantityId.text),
                                    price: parseInt(priceId.text)
                                }
                                socket.sendTextMessage(JSON.stringify(order));
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }
                }
            }
        }
    }
}