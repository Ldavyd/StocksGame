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

    property var symbols: ["TECH","BIO","ENERGY"]
    property string currentSymbol: "TECH"
    property var prices: ({ "TECH": 50.0, "BIO": 120.0, "ENERGY": 35.0 })
    property var holdings: ({"TECH": 0, "BIO": 0, "ENERGY": 0})
    property var bookCache: ({})
    property double balance: 0.0

    ListModel { id: asksModel }
    ListModel { id: bidsModel }

    function refreshOrderBookUI() {
        asksModel.clear();
        bidsModel.clear();
        let data = bookCache[currentSymbol];

        if (!data)
            return;

        for (let i = data.asks.length - 1; i >= 0; i--) {
            asksModel.append({ price: data.asks[i].price, volume: data.asks[i].volume });
        }

        for (let x = 0; data.bids.length > x; x++) {
            bidsModel.append({ price: data.bids[x].price, volume: data.bids[x].volume });
        }
    }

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
                let updatedPrices = Object.assign({}, prices);
                updatedPrices[data.symbol] = data.price;
                prices = updatedPrices;
                console.log("[" + data.symbol + "] KOTES: " + data.quantity + " db @ " + data.price.toFixed(2) + "$");
            } else if (data.type === "ORDER_BOOK_UPDATE") {
                bookCache[data.symbol] = data;
                if (data.lastPrice !== undefined) {
                    let updatedPrices = Object.assign({}, prices);
                    updatedPrices[data.symbol] = data.lastPrice;
                    prices = updatedPrices;
                }
                if (data.symbol === currentSymbol) {
                    refreshOrderBookUI();
                }
            } else if (data.type === "PORTFOLIO_UPDATE") {
                balance = data.balance;
                holdings = data.holdings;
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 20

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Repeater {
                model: symbols
                delegate: Rectangle {
                    Layout.fillWidth: true
                    height: 60
                    radius: 8
                    color: currentSymbol === modelData ? "#334155" : "#1E293B"
                    border.color: currentSymbol === modelData ? "#38BDF8" : "transparent"
                    border.width: 2

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            currentSymbol = modelData;
                            refreshOrderBookUI();
                        }
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 15
                        Text {
                            text: modelData
                            color: "#F8FAFC"
                            font.pixelSize: 18
                            font.bold: true
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: "$" + (prices[modelData] || 0).toFixed(2)
                            color: "#10B981"
                            font.pixelSize: 20
                            font.bold: true
                        }
                    }
                }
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
                        text: "ORDER BOOK (" + currentSymbol + ")"
                        color: "#94A3B8"
                        font.pixelSize: 14
                        font.bold: true
                        Layout.alignment: Qt.AlignHCenter
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "Price"; color: "#64748B"; Layout.fillWidth: true }
                        Text { text: "Quantity"; color: "#64748B"; Layout.alignment: Qt.AlignRight }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: asksModel
                        delegate: RowLayout {
                            width: ListView.view.width
                            height: 24
                            Text { text: model.price.toFixed(2); color: "#EF4444"; font.family: "Courier"; Layout.fillWidth: true }
                            Text { text: model.volume; color: "#F8FAFC"; font.family: "Courier"; Layout.alignment: Qt.AlignRight }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 2
                        color: "#334155"
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: bidsModel
                        delegate: RowLayout {
                            width: ListView.view.width
                            height: 24
                            Text { text: model.price.toFixed(2); color: "#10B981"; font.family: "Courier"; Layout.fillWidth: true }
                            Text { text: model.volume; color: "#F8FAFC"; font.family: "Courier"; Layout.alignment: Qt.AlignRight }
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

                    Rectangle {
                        Layout.fillWidth: true
                        height: 75
                        color: "#0F172A"
                        radius: 6
                        border.color: "#334155"

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 5

                            Text {
                                text: "AVAILABLE BALANCE"
                                color: "#64748B"
                                font.pixelSize: 10
                                font.bold: true
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: "$" + balance.toFixed(2)
                                    color: "#10B981"
                                    font.pixelSize: 18
                                    font.bold: true
                                }
                                Item { Layout.fillWidth: true }
                                Text {
                                    text: (holdings[currentSymbol] || 0) + " " + currentSymbol
                                    color: "#38BDF8"
                                    font.pixelSize: 18
                                    font.bold: true
                                }
                            }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 2; color: "#334155" }

                    Text {
                        text: "ORDER ENTRY (" + currentSymbol + ")"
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
                                    symbol: currentSymbol,
                                    side: "BUY",
                                    quantity: parseInt(quantityId.text),
                                    price: parseFloat(priceId.text)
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
                                    symbol: currentSymbol,
                                    side: "SELL",
                                    quantity: parseInt(quantityId.text),
                                    price: parseFloat(priceId.text)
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