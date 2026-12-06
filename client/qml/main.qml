import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebSockets

Window {
    width: 1280
    height: 800
    visible: true
    title: qsTr("StockGame Terminal - Alpha")
    color: "#0F172A"

    property var symbols: []
    property string currentSymbol: ""
    property string selectedOrderType: "LIMIT"
    property var prices: ({})
    property var priceHistory: ({})
    property var holdings: ({})
    property var bookCache: ({})
    property double balance: 0.0
    property int maxHistoryPoints: 60

    ListModel { id: asksModel }
    ListModel { id: bidsModel }
    ListModel { id: openOrdersModel }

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

    function recordPriceTick(symbol, newPrice) {
        let updatedHistory = Object.assign({}, priceHistory);
        let series = updatedHistory[symbol] ? updatedHistory[symbol].slice() : [];
        series.push(newPrice);
        if (series.length > maxHistoryPoints) {
            series.shift();
        }
        updatedHistory[symbol] = series;
        priceHistory = updatedHistory;

        if (symbol === currentSymbol) {
            priceChart.repaint();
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

                recordPriceTick(data.symbol, data.price);
            } else if (data.type === "ORDER_BOOK_UPDATE") {
                if (symbols.indexOf(data.symbol) === -1) {
                    let updatedSymbols = symbols.slice();
                    updatedSymbols.push(data.symbol);
                    symbols = updatedSymbols;

                    if (currentSymbol === "") {
                        currentSymbol = data.symbol;
                    }
                }

                bookCache[data.symbol] = data;
                if (data.lastPrice !== undefined) {
                    let updatedPrices = Object.assign({}, prices);
                    updatedPrices[data.symbol] = data.lastPrice;
                    prices = updatedPrices;

                    if (!priceHistory[data.symbol] || priceHistory[data.symbol].length === 0) {
                        let updatedHistory = Object.assign({}, priceHistory);
                        updatedHistory[data.symbol] = [data.lastPrice];
                        priceHistory = updatedHistory;
                    }
                }
                if (data.symbol === currentSymbol) {
                    refreshOrderBookUI();
                    priceChart.repaint();
                }
            } else if (data.type === "PORTFOLIO_UPDATE") {
                balance = data.balance;
                holdings = data.holdings;
            } else if (data.type === "OPEN_ORDERS_UPDATE") {
                openOrdersModel.clear();
                for (let i = 0; i < data.orders.length; i++) {
                    openOrdersModel.append({
                        orderId: data.orders[i].orderId,
                        symbol: data.orders[i].symbol,
                        side: data.orders[i].side,
                        price: data.orders[i].price,
                        quantity: data.orders[i].quantity
                    });
                }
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
                            priceChart.repaint();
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
                        font.pixelSize: 18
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

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 16

                PriceChart {
                    id: priceChart
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredHeight: 420
                    symbol: currentSymbol
                    pricePoints: priceHistory[currentSymbol] || [prices[currentSymbol]]
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 220
                    color: "#1E293B"
                    radius: 8

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 8

                        Text {
                            text: "OPEN ORDERS (" + openOrdersModel.count + ")"
                            color: "#94A3B8"
                            font.pixelSize: 13
                            font.bold: true
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            height: 1
                            color: "#334155"
                        }

                        Text {
                            visible: openOrdersModel.count === 0
                            text: "No active limit orders"
                            color: "#64748B"
                            font.italic: true
                            Layout.alignment: Qt.AlignCenter
                            Layout.fillHeight: true
                        }

                        ListView {
                            visible: openOrdersModel.count > 0
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            spacing: 6
                            model: openOrdersModel

                            delegate: Rectangle {
                                width: ListView.view.width
                                height: 40
                                color: "#0F172A"
                                radius: 6
                                border.color: "#334155"

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 8
                                    spacing: 10

                                    Rectangle {
                                        width: 44
                                        height: 22
                                        radius: 4
                                        color: model.side === "BUY" ? "#064E3B" : "#7F1D1D"
                                        Text {
                                            anchors.centerIn: parent
                                            text: model.side
                                            color: model.side === "BUY" ? "#10B981" : "#EF4444"
                                            font.pixelSize: 11
                                            font.bold: true
                                        }
                                    }

                                    Text {
                                        text: model.symbol
                                        color: "#F8FAFC"
                                        font.bold: true
                                        font.pixelSize: 13
                                    }

                                    Text {
                                        text: model.quantity + " db @ $" + model.price.toFixed(2)
                                        color: "#94A3B8"
                                        font.family: "Courier"
                                        font.pixelSize: 12
                                        Layout.fillWidth: true
                                    }

                                    Button {
                                        implicitWidth: 64
                                        implicitHeight: 26
                                        text: "Cancel"
                                        contentItem: Text {
                                            text: parent.text
                                            color: "#F8FAFC"
                                            font.pixelSize: 11
                                            font.bold: true
                                            horizontalAlignment: Text.AlignHCenter
                                            verticalAlignment: Text.AlignVCenter
                                        }
                                        background: Rectangle {
                                            color: parent.hovered ? "#DC2626" : "#334155"
                                            radius: 4
                                        }
                                        onClicked: {
                                            let cancelRequest = {
                                                action: "CANCEL_ORDER",
                                                symbol: model.symbol,
                                                orderId: model.orderId
                                            };
                                            socket.sendTextMessage(JSON.stringify(cancelRequest));
                                        }
                                    }
                                }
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
                        font.pixelSize: 14
                        font.bold: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Button {
                            Layout.fillWidth: true
                            text: "LIMIT"
                            contentItem: Text {
                                text: parent.text
                                color: selectedOrderType === "LIMIT" ? "#0F172A" : "#94A3B8"
                                horizontalAlignment: Text.AlignHCenter
                                font.bold: true
                            }
                            background: Rectangle {
                                color: selectedOrderType === "LIMIT" ? "#38BDF8" : "#334155"
                                radius: 4
                            }
                            onClicked: selectedOrderType = "LIMIT"
                        }

                        Button {
                            Layout.fillWidth: true
                            text: "MARKET"
                            contentItem: Text {
                                text: parent.text
                                color: selectedOrderType === "MARKET" ? "#0F172A" : "#94A3B8"
                                horizontalAlignment: Text.AlignHCenter
                                font.bold: true
                            }
                            background: Rectangle {
                                color: selectedOrderType === "MARKET" ? "#38BDF8" : "#334155"
                                radius: 4
                            }
                            onClicked: selectedOrderType = "MARKET"
                        }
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
                        enabled: selectedOrderType === "LIMIT"
                        placeholderText: selectedOrderType === "LIMIT" ? "Limit Price (e.g. 50.0)" : "Market Price (Best Available)"
                        text: selectedOrderType === "MARKET" ? "" : text
                        color: enabled ? "white" : "#64748B"
                        background: Rectangle {
                            color: parent.enabled ? "#334155" : "#1E293B"
                            border.color: parent.enabled ? "transparent" : "#334155"
                            radius: 4
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Button {
                            Layout.fillWidth: true
                            text: selectedOrderType === "MARKET" ? "MARKET BUY" : "LIMIT BUY"
                            contentItem: Text { text: parent.text; color: "white"; horizontalAlignment: Text.AlignHCenter; font.bold: true }
                            background: Rectangle { color: "#10B981"; radius: 4 }
                            onClicked: {
                                let inQuantity = parseInt(quantityId.text);
                                let inPrice = selectedOrderType === "LIMIT" ? parseFloat(priceId.text) : 0.0;
                                if (isNaN(inQuantity) || inQuantity <= 0)
                                    return;
                                if (selectedOrderType === "LIMIT" && (isNaN(inPrice) || inPrice <= 0))
                                    return;

                                let order = {
                                    action: "ORDER",
                                    symbol: currentSymbol,
                                    orderType: selectedOrderType,
                                    side: "BUY",
                                    quantity: inQuantity,
                                    price: inPrice
                                }
                                socket.sendTextMessage(JSON.stringify(order));
                            }
                        }

                        Button {
                            Layout.fillWidth: true
                            text: selectedOrderType === "MARKET" ? "MARKET SELL" : "LIMIT SELL"
                            contentItem: Text { text: parent.text; color: "white"; horizontalAlignment: Text.AlignHCenter; font.bold: true }
                            background: Rectangle { color: "#EF4444"; radius: 4 }
                            onClicked: {
                                let inQuantity = parseInt(quantityId.text);
                                let inPrice = selectedOrderType === "LIMIT" ? parseFloat(priceId.text) : 0.0;
                                if (isNaN(inQuantity) || inQuantity <= 0)
                                    return;
                                if (selectedOrderType === "LIMIT" && (isNaN(inPrice) || inPrice <= 0))
                                    return;

                                let order = {
                                    action: "ORDER",
                                    symbol: currentSymbol,
                                    orderType: selectedOrderType,
                                    side: "SELL",
                                    quantity: inQuantity,
                                    price: inPrice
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