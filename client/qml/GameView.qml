import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root
    anchors.fill: parent
    anchors.margins: 20
    spacing: 20

    property string currentServerName: ""
    property string matchStatus: "WAITING"
    property int matchRemainingSeconds: 0
    property var symbols: []
    property string currentSymbol: ""
    property string selectedOrderType: "LIMIT"
    property var prices: ({})
    property var priceHistory: ({})
    property var holdings: ({})
    property double balance: 0.0

    property var asksModel
    property var bidsModel
    property var openOrdersModel
    property var newsModel

    signal leaveMatchRequested()
    signal symbolSelected(string symbol)
    signal orderTypeSelected(string orderType)
    signal submitOrderRequested(string symbol, string orderType, string side, int quantity, double price)
    signal cancelOrderRequested(string symbol, var orderId)

    function repaintChart() {
        priceChart.repaint();
    }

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
        visible: root.matchStatus === "WAITING"
        Layout.fillWidth: true
        height: 36
        radius: 6
        color: "#78350F"
        border.color: "#FBBF24"

        Text {
            anchors.centerIn: parent
            text: "Game starts in: " + root.formatTime(root.matchRemainingSeconds)
            color: "#FDE68A"
            font.pixelSize: 13
            font.bold: true
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        Rectangle {
            Layout.preferredWidth: 280
            height: 56
            radius: 8
            color: "#1E293B"
            border.color: root.matchStatus === "RUNNING" ? "#10B981" : "#FBBF24"
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        text: root.currentServerName
                        color: "#F8FAFC"
                        font.pixelSize: 13
                        font.bold: true
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    Text {
                        text: root.matchStatus === "WAITING" ? "STARTS IN" : "TIME REMAINING"
                        color: root.matchStatus === "RUNNING" ? "#10B981" : "#FBBF24"
                        font.pixelSize: 10
                        font.bold: true
                    }
                }

                Text {
                    text: root.formatTime(root.matchRemainingSeconds)
                    color: root.matchStatus === "RUNNING" ? "#38BDF8" : "#FBBF24"
                    font.pixelSize: 20
                    font.bold: true
                    font.family: "Courier"
                }

                Button {
                    text: "Leave"
                    implicitWidth: 54
                    implicitHeight: 28
                    contentItem: Text {
                        text: parent.text
                        color: "#94A3B8"
                        font.pixelSize: 11
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: parent.hovered ? "#334155" : "#0F172A"
                        radius: 4
                    }
                    onClicked: root.leaveMatchRequested()
                }
            }
        }

        Flow {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            spacing: 8
            Repeater {
            model: root.symbols
            delegate: Rectangle {
                Layout.fillWidth: true
                width: 200
                height: 60
                radius: 8
                color: root.currentSymbol === modelData ? "#334155" : "#1E293B"
                border.color: root.currentSymbol === modelData ? "#38BDF8" : "transparent"
                border.width: 2

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        root.symbolSelected(modelData);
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
            clip: true

            PriceChart {
                id: priceChart
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredHeight: 420
                symbol: root.currentSymbol
                pricePoints: root.priceHistory[root.currentSymbol] || []
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 220
                color: "#1E293B"
                radius: 8
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    Text {
                        text: "OPEN ORDERS (" + root.openOrdersModel.count + ")"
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
                        visible: root.openOrdersModel.count === 0
                        text: "No active limit orders"
                        color: "#64748B"
                        font.italic: true
                        Layout.alignment: Qt.AlignCenter
                        Layout.fillHeight: true
                    }

                    ListView {
                        visible: root.openOrdersModel.count > 0
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 6
                        model: root.openOrdersModel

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
                                        root.cancelOrderRequested(model.symbol, model.orderId)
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
            clip: true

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
                                text: "$" + root.balance.toFixed(2)
                                color: "#10B981"
                                font.pixelSize: 18
                                font.bold: true
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: (root.holdings[root.currentSymbol] || 0) + " " + root.currentSymbol
                                color: "#38BDF8"
                                font.pixelSize: 18
                                font.bold: true
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 2
                    color: "#334155"
                }

                Text {
                    text: "ORDER ENTRY (" + root.currentSymbol + ")"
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
                            color: root.selectedOrderType === "LIMIT" ? "#0F172A" : "#94A3B8"
                            horizontalAlignment: Text.AlignHCenter
                            font.bold: true
                        }

                        background: Rectangle {
                            color: root.selectedOrderType === "LIMIT" ? "#38BDF8" : "#334155"
                            radius: 4
                        }

                        onClicked: {
                            root.orderTypeSelected("LIMIT")
                        }
                    }

                    Button {
                        Layout.fillWidth: true
                        text: "MARKET"

                        contentItem: Text {
                            text: parent.text
                            color: root.selectedOrderType === "MARKET" ? "#0F172A" : "#94A3B8"
                            horizontalAlignment: Text.AlignHCenter
                            font.bold: true
                        }

                        background: Rectangle {
                            color: root.selectedOrderType === "MARKET" ? "#38BDF8" : "#334155"
                            radius: 4
                        }

                        onClicked: {
                            priceId.text = ""
                            root.orderTypeSelected("MARKET")
                        }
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
                    enabled: root.selectedOrderType === "LIMIT"
                    placeholderText: root.selectedOrderType === "LIMIT" ? "Limit Price (e.g. 50.0)" : "Market Price (Best Available)"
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
                        text: root.selectedOrderType === "MARKET" ? "MARKET BUY" : "LIMIT BUY"

                        contentItem: Text {
                            text: parent.text
                            color: "white"
                            horizontalAlignment: Text.AlignHCenter
                            font.bold: true
                        }

                        background: Rectangle {
                            color: "#10B981"
                            radius: 4
                        }

                        onClicked: {
                            let inQuantity = parseInt(quantityId.text);
                            priceId.text.replace(",", ".");
                            let inPrice = selectedOrderType === "LIMIT" ? parseFloat(priceId.text) : 0.0;
                            if (isNaN(inQuantity) || inQuantity <= 0)
                                return;
                            if (selectedOrderType === "LIMIT" && (isNaN(inPrice) || inPrice <= 0))
                                return;
                            root.submitOrderRequested(root.currentSymbol, root.selectedOrderType, "BUY", inQuantity, inPrice)
                        }
                    }

                    Button {
                        Layout.fillWidth: true
                        text: selectedOrderType === "MARKET" ? "MARKET SELL" : "LIMIT SELL"

                        contentItem: Text {
                            text: parent.text
                            color: "white"
                            horizontalAlignment: Text.AlignHCenter
                            font.bold: true
                        }

                        background: Rectangle {
                            color: "#EF4444"
                            radius: 4
                        }

                        onClicked: {
                            let inQuantity = parseInt(quantityId.text);
                            priceId.text.replace(",", ".");
                            let inPrice = selectedOrderType === "LIMIT" ? parseFloat(priceId.text) : 0.0;
                            if (isNaN(inQuantity) || inQuantity <= 0)
                                return;
                            if (selectedOrderType === "LIMIT" && (isNaN(inPrice) || inPrice <= 0))
                                return;

                            root.submitOrderRequested(root.currentSymbol, root.selectedOrderType, "SELL", inQuantity, inPrice)
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: "LIVE MARKET NEWS"
                        color: "#94A3B8"
                        font.pixelSize: 12
                        font.bold: true
                    }
                    Item { Layout.fillWidth: true }
                    Rectangle {
                        width: 8
                        height: 8
                        radius: 4
                        color: "#10B981"
                    }
                }

                Text {
                    visible: root.newsModel.count === 0
                    text: "Waiting for breaking news..."
                    color: "#64748B"
                    font.italic: true
                    font.pixelSize: 12
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 10
                }

                ListView {
                    visible: root.newsModel.count > 0
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 8
                    model: root.newsModel

                    delegate: Rectangle {
                        width: ListView.view.width
                        height: newsCol.implicitHeight + 14
                        color: "#0F172A"
                        radius: 6
                        border.color: model.sentiment === "Positive" ? "#064E3B" : "#7F1D1D"
                        border.width: 1

                        ColumnLayout {
                            id: newsCol
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 7
                            spacing: 4

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 6

                                Rectangle {
                                    width: badgeTxt.implicitWidth + 10
                                    height: 18
                                    radius: 3
                                    color: model.sentiment === "Positive" ? "#064E3B" : "#7F1D1D"

                                    Text {
                                        id: badgeTxt
                                        anchors.centerIn: parent
                                        text: model.symbol + " " + model.impactText
                                        color: model.sentiment === "Positive" ? "#10B981" : "#EF4444"
                                        font.pixelSize: 10
                                        font.bold: true
                                        font.family: "Courier"
                                    }
                                }

                                Item { Layout.fillWidth: true }

                                Text {
                                    text: model.time
                                    color: "#64748B"
                                    font.pixelSize: 10
                                    font.family: "Courier"
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: model.headline
                                color: "#E2E8F0"
                                font.pixelSize: 11
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
            }
        }
    }
}