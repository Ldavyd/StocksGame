#ifndef TRADESERVER_H
#define TRADESERVER_H

#include <QObject>
#include <QWebSocketServer>
#include <QWebSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QTimer>
#include <random>

#include <OrderBook.h>
#include <PortfolioManager.h>

using namespace std;

class TradeServer : public QObject {
    Q_OBJECT
public:
    explicit TradeServer(qint16 port, QObject *parent = nullptr): QObject(parent), orderCounter(1), playerCounter(1) {
        orderBooks.emplace("TECH", OrderBook("TECH", 50.0));
        orderBooks.emplace("BIO", OrderBook("BIO", 120.0));
        orderBooks.emplace("ENERGY", OrderBook("ENERGY", 35.0));

        server = new QWebSocketServer("QtStocksGame server", QWebSocketServer::NonSecureMode, this);
        if (server->listen(QHostAddress::Any, port)) {
            qDebug() << "Szerver fut a " << port << " porton.\n";
            connect(server, &QWebSocketServer::newConnection, this, &TradeServer::onNewConnection);

            QTimer* tradeAgentTimer = new QTimer(this);
            connect(tradeAgentTimer, &QTimer::timeout, this, &TradeServer::simulateMarket);
            tradeAgentTimer->start(1000);
        } else {
            qDebug() << "[SERVER HIBA]" << server->errorString();
        }
    }

private slots:
    void onNewConnection() {
        QWebSocket* client = server->nextPendingConnection();

        string playerId = "Player_" + to_string(playerCounter++);
        clients[client] = playerId;
        qDebug() << playerId << " csatlakozott!\n";

        portfolioManager.initPlayer(playerId);
        sendPortfolioUpdate(client, playerId);

        for (auto& [symbol, book] : orderBooks) {
            QJsonObject snapshot = book.getOrderBookSnapshot();
            client->sendTextMessage(QJsonDocument(snapshot).toJson(QJsonDocument::Compact));
        }

        connect(client, &QWebSocket::textMessageReceived, this, [this, client](const QString message){
            QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
            if (!doc.isObject())
                return;

            QJsonObject obj = doc.object();
            if (obj["action"].toString() == "ORDER") {
                string symbol = obj["symbol"].toString().toStdString();
                double price = obj["price"].toDouble();
                int quantity = obj["quantity"].toInt();
                OrderType type = (obj["orderType"].toString() == "MARKET")? OrderType::Market : OrderType::Limit;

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
            } else if (obj["action"].toString() == "CANCEL_ORDER") {
                string symbol = obj["symbol"].toString().toStdString();
                unsigned long long orderId = static_cast<unsigned long long>(obj["orderId"].toInteger());
                string playerId = clients[client];

                if (orderBooks.find(symbol) == orderBooks.end()) return;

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
            qDebug() << clients[client] << " lecsatlakozott.\n";
            clients.remove(client);
            client->deleteLater();
        });
    }

    void simulateMarket() {
        static default_random_engine engine(time(nullptr));
        static uniform_real_distribution<double> priceDist(0.1,1.5);
        static uniform_int_distribution<int> quantityDist(1, 20);
        static uniform_int_distribution<int> sideDist(0,1);
        static uniform_int_distribution<int> actionDist(1, 100);

        for (auto& [symbol, book] : orderBooks) {
            double currentPrice = book.getLastPrice();
            double spread = max(0.05, currentPrice * 0.025);
            uniform_real_distribution<double> priceDist(0.05, spread);

            Order tradeAgentOrder;
            tradeAgentOrder.orderId = orderCounter++;
            tradeAgentOrder.symbolName = symbol;
            tradeAgentOrder.playerId = "TradeAgent";
            tradeAgentOrder.orderType = OrderType::Limit;
            tradeAgentOrder.quantity = static_cast<unsigned int>(quantityDist(engine));
            tradeAgentOrder.timestamp = time(nullptr);

            tradeAgentOrder.orderSide = (sideDist(engine) == 0) ? OrderSide::BUY : OrderSide::SELL;

            if (actionDist(engine) <= 30) {
                tradeAgentOrder.orderType = OrderType::Market;
                tradeAgentOrder.price = 0.0;
            } else {
                tradeAgentOrder.orderType = OrderType::Limit;
                if (tradeAgentOrder.orderSide == OrderSide::BUY) {
                    tradeAgentOrder.price = max(1.0, currentPrice - priceDist(engine));
                } else {
                    tradeAgentOrder.price = currentPrice + priceDist(engine);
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
    }
private:
    void broadcastMessage(const QString& message) {
        for (QWebSocket* client : clients.keys()){
            client->sendTextMessage(message);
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

    int playerCounter;
    QWebSocketServer *server;
    QMap<QWebSocket*, string> clients;
    unsigned long long orderCounter;
    map<string, OrderBook> orderBooks;
    PortfolioManager portfolioManager;
};

#endif // TRADESERVER_H
