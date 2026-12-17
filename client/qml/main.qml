import QtQuick
import QtWebSockets

Window {
    id: root
    width: 1280
    height: 800
    visible: true
    title: qsTr("StockGame")
    color: "#0F172A"

    property string screenState: "LOBBY"
    property string lobbyUrl: "ws://localhost:12345"

    property string currentServerName: ""
    property string matchStatus: "WAITING"
    property int matchRemainingSeconds: 0
    property var matchResults: ({})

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
    ListModel { id: newsModel }
    ListModel { id: serverListModel }

    function resetGameState() {
        symbols = [];
        currentSymbol = "";
        selectedOrderType = "LIMIT";
        prices = ({});
        priceHistory = ({});
        holdings = ({});
        bookCache = ({});
        balance = 0.0;
        asksModel.clear();
        bidsModel.clear();
        openOrdersModel.clear();
        newsModel.clear();
    }

    function connectToUrl(targetUrl) {
        socket.active = false;
        socket.url = targetUrl;
        socket.active = true;
    }

    function joinServer(serverItem) {
        resetGameState();
        currentServerName = serverItem.name;
        matchStatus = serverItem.status;
        matchRemainingSeconds = serverItem.remainingSeconds;
        screenState = "GAME";
        connectToUrl("ws://localhost:" + serverItem.port);
    }

    function returnToLobby() {
        resetGameState();
        matchResults = ({});
        currentServerName = "";
        screenState = "LOBBY";
        serverListModel.clear();
        connectToUrl(lobbyUrl);
    }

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
            gameView.repaintChart();
        }
    }

    Timer {
        interval: 3000
        running: screenState === "LOBBY" && socket.status !== WebSocket.Open && socket.status !== WebSocket.Connecting
        repeat: true
        onTriggered: connectToUrl(lobbyUrl)
    }

    WebSocket {
        id: socket
        url: lobbyUrl
        active: true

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
                    gameView.repaintChart();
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
            } else if (data.type === "MARKET_NEWS") {
                newsModel.insert(0, {
                    symbol: data.symbol,
                    headline: data.text,
                    sentiment: data.sentiment,
                    impactText: data.impactText,
                    time: data.time
                });
                if (newsModel.count > 20) {
                    newsModel.remove(20);
                }
            } else if (data.type === "SERVER_LIST") {
                serverListModel.clear();
                for (let z = 0; z < data.servers.length; z++) {
                    serverListModel.append(data.servers[z]);
                }
            } else if (data.type === "MATCH_STATUS") {
                matchStatus = data.status;
                matchRemainingSeconds = data.remainingSeconds;
            } else if (data.type === "MATCH_ENDED") {
                matchResults = data;
                screenState = "RESULTS";
            }
        }
    }

    LobbyView {
        anchors.fill: parent
        anchors.margins: 32
        visible: root.screenState === "LOBBY"

        lobbyUrl: root.lobbyUrl
        socketStatus: socket.status
        serverModel: serverListModel

        onReconnectRequested: root.connectToUrl(root.lobbyUrl)
        onJoinServerRequested: (serverItem) => root.joinServer(serverItem)
    }

    GameView {
        id: gameView
        anchors.fill: parent
        anchors.margins: 16
        visible: root.screenState === "GAME"

        currentServerName: root.currentServerName
        matchStatus: root.matchStatus
        matchRemainingSeconds: root.matchRemainingSeconds
        symbols: root.symbols
        currentSymbol: root.currentSymbol
        selectedOrderType: root.selectedOrderType
        prices: root.prices
        priceHistory: root.priceHistory
        holdings: root.holdings
        balance: root.balance

        asksModel: asksModel
        bidsModel: bidsModel
        openOrdersModel: openOrdersModel
        newsModel: newsModel

        onLeaveMatchRequested: root.returnToLobby()
        onSymbolSelected: (symbol) => {
            root.currentSymbol = symbol;
            root.refreshOrderBookUI();
            gameView.repaintChart();
        }
        onOrderTypeSelected: (orderType) => {
            root.selectedOrderType = orderType;
        }
        onSubmitOrderRequested: (symbol, orderType, side, quantity, price) => {
            socket.sendTextMessage(JSON.stringify({
                action: "ORDER",
                symbol: symbol,
                orderType: orderType,
                side: side,
                quantity: quantity,
                price: price
            }));
        }
        onCancelOrderRequested: (symbol, orderId) => {
            socket.sendTextMessage(JSON.stringify({
                action: "CANCEL_ORDER",
                symbol: symbol,
                orderId: orderId
            }));
        }
    }

    GameResultView {
        anchors.fill: parent
        visible: root.screenState === "RESULTS"

        matchResults: root.matchResults
        fallbackServerName: root.currentServerName

        onReturnToLobbyRequested: root.returnToLobby()
    }
}
