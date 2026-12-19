#ifndef TRADESERVER_H
#define TRADESERVER_H

#include <QObject>
#include <QWebSocketServer>
#include <QWebSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QTimer>
#include <utility>
#include <random>

#include <OrderBook.h>
#include <PortfolioManager.h>
#include <NewsGenerator.h>

using namespace std;

enum class MatchState {
    WAITING,
    RUNNING,
    FINISHED
};

class TradeServer : public QObject {
    Q_OBJECT
public:
    explicit TradeServer(
                    qint16 port,
                    const QString& serverName,
                    const vector<pair<string, double>>& initialSymbols,
                    int startDelaySeconds,
                    int durationSeconds,
                    QObject *parent = nullptr)
                            : QObject(parent),
                            serverPort(port),
                            name(serverName),
                            orderCounter(1),
                            playerCounter(1),
                            durationSec(durationSeconds)
    {
        for (const auto& [symbol, startPrice] : initialSymbols) {
            orderBooks.emplace(symbol, OrderBook(symbol, startPrice));
        }
        prefillOrderBooks();
        onTargetPriceChanged();

        if (startDelaySeconds > 0) {
            state = MatchState::WAITING;
            remainingSec = startDelaySeconds;
        } else {
            state = MatchState::RUNNING;
            remainingSec = durationSeconds;
        }

        server = new QWebSocketServer(serverName, QWebSocketServer::NonSecureMode, this);
        if (server->listen(QHostAddress::Any, port)) {
            qDebug() << "Szerver fut a " << port << " porton.\n";
            connect(server, &QWebSocketServer::newConnection, this, &TradeServer::onNewConnection);

            tradeAgentTimer = new QTimer(this);
            connect(tradeAgentTimer, &QTimer::timeout, this, &TradeServer::simulateMarket);

            newsTimer = new QTimer(this);
            connect(newsTimer, &QTimer::timeout, this, &TradeServer::publishMarketNews);

            matchTimer = new QTimer(this);
            connect(matchTimer, &QTimer::timeout, this, &TradeServer::onMatchTick);
            matchTimer->start(1000);

            changeTargetPrices = new QTimer(this);
            connect(changeTargetPrices, &QTimer::timeout, this, &TradeServer::onTargetPriceChanged);

            if (state == MatchState::RUNNING) {
                tradeAgentTimer->start(1000);
                newsTimer->start(10000);
                changeTargetPrices->start(100000);
            }
        } else {
            qDebug() << "[SERVER HIBA]" << server->errorString();
        }
    }

    ~TradeServer() override {
        stopServer(false);
    }

    void stopServer(bool finished = true) {
        if (state == MatchState::FINISHED)
            return;

        state = MatchState::FINISHED;
        remainingSec = 0;

        if (tradeAgentTimer)
            tradeAgentTimer->stop();

        if (newsTimer)
            newsTimer->stop();

        if (matchTimer)
            matchTimer->stop();

        if (changeTargetPrices)
            changeTargetPrices->stop();

        QJsonObject statusJson;
        statusJson["type"] = "MATCH_STATUS";
        statusJson["status"] = statusString();
        statusJson["remainingSeconds"] = remainingSec;
        broadcastMessage(QJsonDocument(statusJson).toJson(QJsonDocument::Compact));

        struct PlayerResult {
            string playerId;
            double finalScore;
            string favouriteSymbol;
        };

        vector<PlayerResult> leaderboard;
        const auto& allPlayers = portfolioManager.getAllPlayers();

        for (const auto& [playerId, profile] : allPlayers) {
            double stocksValue = 0.0;
            double stuckLimitOrdersValue = 0.0;
            for (const auto& [symbol, quantity] : profile.holdings) {
                auto bookIt = orderBooks.find(symbol);
                if (bookIt != orderBooks.end()) {
                    stocksValue += quantity * bookIt->second.getLastPrice();
                }
            }

            for (const auto& [symbol, book] : orderBooks) {
                vector<Order> openOrders = book.getPlayerOpenOrders(playerId);
                for (const auto& ord : openOrders) {
                    if (ord.orderSide == OrderSide::BUY) {
                        stuckLimitOrdersValue += ord.price * ord.quantity;
                    } else {
                        stocksValue += ord.quantity * book.getLastPrice();
                    }
                }
            }

            double totalScore = profile.balance + stocksValue + stuckLimitOrdersValue;
            string favouriteSymbol = portfolioManager.getMostTradedSymbol(playerId);

            leaderboard.push_back( {playerId, totalScore, favouriteSymbol} );
        }

        sort(leaderboard.begin(), leaderboard.end(), [](const PlayerResult& a, const PlayerResult& b) {
                return a.finalScore > b.finalScore;
                });

        int totalPlayers = static_cast<int>(leaderboard.size());
        const auto currentClients = clients;

        for (auto it = currentClients.begin(); it != currentClients.end(); ++it) {
            QWebSocket* client = it.key();
            const string& playerId = it.value();

            int rank = totalPlayers;
            double score = 0.0;
            string favouriteSymbol = "None";

            for (int i = 0; i < totalPlayers; ++i) {
                if (leaderboard[i].playerId == playerId) {
                    rank = i + 1;
                    score = leaderboard[i].finalScore;
                    favouriteSymbol = leaderboard[i].favouriteSymbol;
                    break;
                }
            }

            QJsonObject endMessage;
            endMessage["type"] = "MATCH_ENDED";
            endMessage["serverName"] = name;
            endMessage["rank"] = rank;
            endMessage["totalPlayers"] = totalPlayers;
            endMessage["finalScore"] = score;
            endMessage["favouriteSymbol"] = QString::fromStdString(favouriteSymbol);

            client->sendTextMessage(QJsonDocument(endMessage).toJson(QJsonDocument::Compact));
        }

        if (server && server->isListening()) {
            server->close();
        }
        emit matchUpdated(serverPort, statusString(), remainingSec, clients.size());

        if (finished) {
            QTimer::singleShot(250, this, [this]() {
                emit matchFinished(serverPort);
            });
        }
    }

    QString statusString() const {
        switch (state) {
        case MatchState::WAITING:  return "WAITING";
        case MatchState::RUNNING:  return "RUNNING";
        case MatchState::FINISHED: return "FINISHED";
        }
        return "UNKNOWN";
    }

    int getRemainingSeconds() const {
        return remainingSec;
    }

    int getPlayerCount() const {
        return clients.size();
    }

signals:
    void matchUpdated(quint16 port, const QString& status, int remainingSeconds, int playerCount);
    void matchFinished(quint16 port);

private slots:

    void onTargetPriceChanged() {
        if (state == MatchState::FINISHED)
            return;

        static default_random_engine engine(time(nullptr));

        for (auto& [symbol, book] : orderBooks) {
            double bias = newsGenerator.getBias(symbol);

            if (abs(bias) > 0.0001) {
                continue;
            }

            double currentPrice = book.getLastPrice();
            uniform_real_distribution<double> targetRange(currentPrice * 0.85, currentPrice * 1.15);
            targetPrices[symbol] = targetRange(engine);
        }
    }

    void onMatchTick() {
        if (state == MatchState::FINISHED)
            return;

        if (remainingSec > 0) {
            remainingSec--;
        }

        if (state == MatchState::WAITING && remainingSec <= 0) {
            state = MatchState::RUNNING;
            remainingSec = durationSec;

            if (tradeAgentTimer)
                tradeAgentTimer->start(1000);

            if (newsTimer)
                newsTimer->start(10000);

            if (changeTargetPrices)
                changeTargetPrices->start(100000);

            qDebug() << "[MATCH SERVER]" << name << "started! Duration:" << durationSec << "sec";

        } else if (state == MatchState::RUNNING && remainingSec <= 0) {
            qDebug() << "[MATCH SERVER]" << name << "stopped!";

            stopServer();
            return;
        }

        QJsonObject statusJson;
        statusJson["type"] = "MATCH_STATUS";
        statusJson["status"] = statusString();
        statusJson["remainingSeconds"] = remainingSec;
        broadcastMessage(QJsonDocument(statusJson).toJson(QJsonDocument::Compact));

        emit matchUpdated(serverPort, statusString(), remainingSec, clients.size());
    }

    void onNewConnection() {
        QWebSocket* client = server->nextPendingConnection();

        string playerId = "Player_" + to_string(playerCounter++);
        clients[client] = playerId;
        emit matchUpdated(serverPort, statusString(), remainingSec, clients.size());

        qDebug() << playerId << " csatlakozott!\n";

        portfolioManager.initPlayer(playerId);
        sendPortfolioUpdate(client, playerId);

        for (auto& [symbol, book] : orderBooks) {
            QJsonObject snapshot = book.getOrderBookSnapshot();
            client->sendTextMessage(QJsonDocument(snapshot).toJson(QJsonDocument::Compact));
        }

        for (const auto& newsItem : newsGenerator.getRecentNews()) {
            client->sendTextMessage(QJsonDocument(newsItem).toJson(QJsonDocument::Compact));
        }

        QJsonObject initStatus;
        initStatus["type"] = "MATCH_STATUS";
        initStatus["status"] = statusString();
        initStatus["remainingSeconds"] = remainingSec;
        client->sendTextMessage(QJsonDocument(initStatus).toJson(QJsonDocument::Compact));

        connect(client, &QWebSocket::textMessageReceived, this, [this, client](const QString message){
            if (state != MatchState::RUNNING)
                return;

            QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
            if (!doc.isObject())
                return;

            QJsonObject obj = doc.object();
            if (obj["action"].toString() == "ORDER") {
                string symbol = obj["symbol"].toString().toStdString();
                double price = obj["price"].toDouble();
                int quantity = obj["quantity"].toInt();
                OrderType type = (obj["orderType"].toString() == "MARKET")? OrderType::Market : OrderType::Limit;

                if (orderBooks.find(symbol) == orderBooks.end())
                    return;

                if (type == OrderType::Limit) {

                    if ((quantity <= 0 || price <= 0.0) && type == OrderType::Limit)
                        return;
                }

                OrderSide side = (obj["side"].toString() == "BUY")? OrderSide::BUY : OrderSide::SELL;

                string playerId = clients[client];

                if (type == OrderType::Market) {
                    if (side == OrderSide::BUY) {
                        orderBooks[symbol].calculateMarketBuy(quantity, price);
                        if (quantity == 0) {
                            qDebug() << "[SERVER] Market BUY elutasitva: Nincs elado a konyvben!";
                            return;
                        }
                    }else {
                        qDebug() << "quantity: " << quantity << " price: " << price << "\n";
                        if (quantity <= 0)
                            return;
                        unsigned int availableQuantity = orderBooks[symbol].getAvailableBids(static_cast<unsigned int>(quantity));
                        qDebug() << "quantity: " << quantity << " price: " << price << "\n";
                        if (availableQuantity == 0) {
                            qDebug() << "[SERVER] Market SELL elutasitva: Nincs vevo a konyvben!";
                            return;
                        }
                        quantity = static_cast<int>(availableQuantity);
                    }
                }

                qDebug() << "placeOrder\n";

                if (!portfolioManager.placeOrder(playerId, symbol, type, side, price, quantity)) {
                    qDebug() << "Order elutasitva: Nincs elegendo fedezet! << " << playerId.c_str() << "\n";
                    portfolioManager.profileStats(playerId);
                    return;
                }
                qDebug() << "sendPortfolioUpdate\n";
                sendPortfolioUpdate(client, playerId);

                Order order;
                order.orderId = orderCounter++;
                order.symbolName = symbol;
                order.playerId = playerId;
                order.orderType = type;
                order.orderSide = side;
                order.price = price;
                order.quantity = static_cast<unsigned int>(quantity);
                order.timestamp = time(nullptr);

                qDebug() << "Add to trades\n";

                vector<Trade> trades = orderBooks[symbol].addOrder(order);
                qDebug() << "Trades = " << (trades.empty()?"empty":"not empty") << "\n";

                for (const auto& trade : trades) {
                    portfolioManager.settleTrade(trade);
                    qDebug() << "TradeSettled\n";

                    broadcastPortfolioUpdateToPlayer(trade.buyerId);
                    broadcastPortfolioUpdateToPlayer(trade.sellerId);
                    broadcastOpenOrdersToPlayer(trade.buyerId);
                    broadcastOpenOrdersToPlayer(trade.sellerId);

                    QJsonObject tradeJson;

                    tradeJson["type"] = "TRADE_OCCURED";
                    tradeJson["symbol"] = QString::fromStdString(trade.symbolName);
                    tradeJson["price"] = trade.price;
                    tradeJson["quantity"] = static_cast<int>(trade.quantity);

                    broadcastMessage(QJsonDocument(tradeJson).toJson(QJsonDocument::Compact));
                }
                sendOpenOrdersUpdate(client, playerId);

                QJsonObject snapshot = orderBooks[symbol].getOrderBookSnapshot();
                broadcastMessage(QJsonDocument(snapshot).toJson(QJsonDocument::Compact));

                if (state != MatchState::RUNNING)
                    return;

            } else if (obj["action"].toString() == "CANCEL_ORDER") {
                string symbol = obj["symbol"].toString().toStdString();
                unsigned long long orderId = static_cast<unsigned long long>(obj["orderId"].toInteger());
                string playerId = clients[client];

                if (orderBooks.find(symbol) == orderBooks.end())
                    return;

                Order canceledOrder;
                if (orderBooks[symbol].cancelOrder(orderId, playerId, canceledOrder)) {
                    portfolioManager.refundCanceledOrder(canceledOrder);

                    sendPortfolioUpdate(client, playerId);
                    sendOpenOrdersUpdate(client, playerId);

                    QJsonObject snapshot = orderBooks[symbol].getOrderBookSnapshot();
                    broadcastMessage(QJsonDocument(snapshot).toJson(QJsonDocument::Compact));
                }
            }
        });

        connect(client, &QWebSocket::disconnected, this, [this, client](){
            if (!clients.contains(client)) {
                client->deleteLater();
                return;
            }
            qDebug() << clients[client] << " lecsatlakozott.\n";
            clients.remove(client);
            emit matchUpdated(serverPort, statusString(), remainingSec, clients.size());
            client->deleteLater();
        });
    }

    void publishMarketNews() {

        vector<string> activeSymbols;
        for (const auto& [symbol, book] : orderBooks) {
            activeSymbols.push_back(symbol);
        }

        QJsonObject newsJson = newsGenerator.triggerRandomNews(activeSymbols);
        qDebug() << "[NEWS]" << newsJson["symbol"].toString() << "-" << newsJson["text"].toString();
        broadcastMessage(QJsonDocument(newsJson).toJson(QJsonDocument::Compact));

        for (auto& [symbol, book] : orderBooks) {
            double bias = newsGenerator.getBias(symbol);
            if (abs(bias) > 0.0001) {
                double currentPrice = book.getLastPrice();
                targetPrices[symbol] = round(max(2.0, currentPrice * (1.0 + bias * 2.5)) * 100.0) / 100.0;
            }
        }
    }

    void simulateMarket() {
        if (state != MatchState::RUNNING)
            return;

        static default_random_engine engine(time(nullptr));
        static uniform_int_distribution<int> chanceDist(1, 100);
        static uniform_int_distribution<int> quantityPassiveDist(8, 22);
        static uniform_int_distribution<int> quantityActiveDist(2, 8);

        for (auto& [symbol, book] : orderBooks) {
            double currentPrice = book.getLastPrice();
            double bias = newsGenerator.getBias(symbol);

            if (targetPrices.find(symbol) == targetPrices.end()) {
                targetPrices[symbol] = currentPrice;
            }
            double target = targetPrices[symbol];
            double specPull = max(-0.5, min(0.5, ((target - currentPrice) / max(1.0, currentPrice)) * 5.0));
            double newsPull = max(-1.0, min(1.0, bias / 0.03));
            double strength = max(-1.0, min(1.0, specPull + newsPull));

            int buyChance = 50 + static_cast<int>(strength * 30.0);
            double step = max(0.05, currentPrice * 0.002);
            uniform_real_distribution<double> spreadDist(0.02, step * 1.5);

            Order tradeAgentOrder;
            tradeAgentOrder.orderId = orderCounter++;
            tradeAgentOrder.symbolName = symbol;
            tradeAgentOrder.playerId = "TradeAgent";
            tradeAgentOrder.orderType = OrderType::Limit;
            tradeAgentOrder.orderSide = (chanceDist(engine) <= buyChance) ? OrderSide::BUY : OrderSide::SELL;
            tradeAgentOrder.timestamp = time(nullptr);

            bool crossSpread = (chanceDist(engine) <= 35);
            if (crossSpread) {
                tradeAgentOrder.quantity = static_cast<unsigned int>(quantityActiveDist(engine));
                if (tradeAgentOrder.orderSide == OrderSide::BUY) {
                    tradeAgentOrder.price = round((currentPrice + step) * 100.0) / 100.0;
                } else {
                    tradeAgentOrder.price = currentPrice - step;
                }
            } else {
                tradeAgentOrder.quantity = static_cast<unsigned int>(quantityActiveDist(engine));
                double offset = spreadDist(engine);
                if (tradeAgentOrder.orderSide == OrderSide::BUY) {
                    tradeAgentOrder.price = currentPrice - offset;
                } else {
                    tradeAgentOrder.price = currentPrice + offset;
                }
            }

            vector<Trade> trades = book.addOrder(tradeAgentOrder);

            for (const auto& trade : trades) {
                portfolioManager.settleTrade(trade);
                broadcastPortfolioUpdateToPlayer(trade.buyerId);
                broadcastPortfolioUpdateToPlayer(trade.sellerId);
                broadcastOpenOrdersToPlayer(trade.buyerId);
                broadcastOpenOrdersToPlayer(trade.sellerId);

                QJsonObject tradeJson;

                tradeJson["type"] = "TRADE_OCCURED";
                tradeJson["symbol"] = QString::fromStdString(trade.symbolName);
                tradeJson["price"] = trade.price;
                tradeJson["quantity"] = static_cast<int>(trade.quantity);

                broadcastMessage(QJsonDocument(tradeJson).toJson(QJsonDocument::Compact));
            }

            QJsonObject snapshot = book.getOrderBookSnapshot();
            broadcastMessage(QJsonDocument(snapshot).toJson(QJsonDocument::Compact));
        }
        newsGenerator.decaySentiments();
    }
private:
    void broadcastMessage(const QString& message) {
        const QList<QWebSocket*> fixedKeys = clients.keys();
        for (QWebSocket* client : fixedKeys){
            if (client && client->isValid()) {
                client->sendTextMessage(message);
            }
        }
    }

    void sendPortfolioUpdate(QWebSocket* client, const string& playerId) {
        PlayerProfile profile = portfolioManager.getProfile(playerId);
        QJsonObject update;
        update["type"] = "PORTFOLIO_UPDATE";
        update["balance"] = profile.balance;

        QJsonObject holdingsJson;
        for (auto& [symbol, quantity] : profile.holdings) {
            holdingsJson[QString::fromStdString(symbol)] = static_cast<int>(quantity);
        }
        update["holdings"] = holdingsJson;

        client->sendTextMessage(QJsonDocument(update).toJson(QJsonDocument::Compact));
    }

    void broadcastPortfolioUpdateToPlayer(const string& playerId) {
        if (playerId == "TradeAgent")
            return;

        for (auto it = clients.begin(); it != clients.end(); it++) {
            if (it.value() == playerId) {
                sendPortfolioUpdate(it.key(), playerId);
            }
        }
    }

    void sendOpenOrdersUpdate(QWebSocket* client, const string& playerId) {
        QJsonArray ordersArray;

        for (const auto& [symbol, book] : orderBooks) {
            vector<Order> openOrders = book.getPlayerOpenOrders(playerId);
            for (const auto& order : openOrders) {
                QJsonObject orderObj;
                orderObj["orderId"] = static_cast<qint64>(order.orderId);
                orderObj["symbol"] = QString::fromStdString(order.symbolName);
                orderObj["side"] = (order.orderSide == OrderSide::BUY) ? "BUY" : "SELL";
                orderObj["price"] = order.price;
                orderObj["quantity"] = static_cast<int>(order.quantity);
                ordersArray.append(orderObj);
            }
        }

        QJsonObject update;
        update["type"] = "OPEN_ORDERS_UPDATE";
        update["orders"] = ordersArray;
        client->sendTextMessage(QJsonDocument(update).toJson(QJsonDocument::Compact));
    }

    void broadcastOpenOrdersToPlayer(const string& playerId) {
        if (playerId == "TradeAgent") return;

        for (auto it = clients.begin(); it != clients.end(); it++) {
            if (it.value() == playerId) {
                sendOpenOrdersUpdate(it.key(), playerId);
            }
        }
    }

    void prefillOrderBooks() {
        static default_random_engine engine(time(nullptr));
        static uniform_int_distribution<unsigned int> quantityDist(10, 35);
        static uniform_real_distribution<double> spreadDist(0.8, 1.2);

        const int tradeCount = 10;

        for (auto& [symbol, book] : orderBooks) {
            double lastPrice = book.getLastPrice();
            double tradeWindow = max(0.05, lastPrice * 0.002);

            for (int trade = 1; trade <= tradeCount; ++trade) {
                double offset = tradeWindow * trade * spreadDist(engine);

                double bidPrice = round(max(1.0, lastPrice - offset) * 100.0) / 100.0;
                if (bidPrice < lastPrice) {
                    Order buyOrder;
                    buyOrder.orderId = orderCounter++;
                    buyOrder.symbolName = symbol;
                    buyOrder.playerId = "TradeAgent";
                    buyOrder.orderType = OrderType::Limit;
                    buyOrder.orderSide = OrderSide::BUY;
                    buyOrder.price = bidPrice;
                    buyOrder.quantity = quantityDist(engine);
                    buyOrder.timestamp = time(nullptr);
                    book.addOrder(buyOrder);
                }

                double askPrice = round((lastPrice + offset) * 100.0) / 100.0;
                if (askPrice > lastPrice) {
                    Order sellOrder;
                    sellOrder.orderId = orderCounter++;
                    sellOrder.symbolName = symbol;
                    sellOrder.playerId = "TradeAgent";
                    sellOrder.orderType = OrderType::Limit;
                    sellOrder.orderSide = OrderSide::SELL;
                    sellOrder.price = askPrice;
                    sellOrder.quantity = quantityDist(engine);
                    sellOrder.timestamp = time(nullptr);
                    book.addOrder(sellOrder);
                }
            }
        }
    }

    int playerCounter;
    QWebSocketServer *server;
    QMap<QWebSocket*, string> clients;
    unsigned long long orderCounter;
    map<string, OrderBook> orderBooks;
    PortfolioManager portfolioManager;
    NewsGenerator newsGenerator;
    quint16 serverPort;
    QString name;
    MatchState state;
    int durationSec;
    int remainingSec;
    QTimer *tradeAgentTimer = nullptr;
    QTimer *newsTimer = nullptr;
    QTimer *matchTimer = nullptr;
    QTimer *changeTargetPrices = nullptr;
    map<string, double> targetPrices;
};

#endif // TRADESERVER_H
