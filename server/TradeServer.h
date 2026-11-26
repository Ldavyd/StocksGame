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

            QTimer* aiTimer = new QTimer(this);
            connect(aiTimer, &QTimer::timeout, this, &TradeServer::simulateMarket);
            aiTimer->start(1000);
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

                if (orderBooks.find(symbol) == orderBooks.end())
                    return;

                if (quantity <= 0 || price <= 0.0)
                    return;

                OrderSide side = (obj["side"].toString() == "BUY")? OrderSide::BUY : OrderSide::SELL;

                string playerId = clients[client];

                if (!portfolioManager.placeOrder(playerId, symbol, side, price, quantity)) {
                    qDebug() << "Order elutasitva: Nincs elegendo fedezet! << " << playerId.c_str() << "\n";
                    portfolioManager.profileStats(playerId);
                    return;
                }

                sendPortfolioUpdate(client, playerId);

                Order order;
                order.orderId = orderCounter++;
                order.symbolName = symbol;
                order.playerId = playerId;
                order.orderType = OrderType::Limit;
                order.orderSide = side;
                order.price = price;
                order.quantity = static_cast<unsigned int>(quantity);
                order.timestamp = time(nullptr);

                vector<Trade> trades = orderBooks[symbol].addOrder(order);

                for (const auto& trade : trades) {
                    portfolioManager.settleTrade(trade);

                    broadcastPortfolioUpdateToPlayer(trade.buyerId);
                    broadcastPortfolioUpdateToPlayer(trade.sellerId);

                    QJsonObject tradeJson;

                    tradeJson["type"] = "TRADE_OCCURED";
                    tradeJson["symbol"] = QString::fromStdString(trade.symbolName);
                    tradeJson["price"] = trade.price;
                    tradeJson["quantity"] = static_cast<int>(trade.quantity);

                    broadcastMessage(QJsonDocument(tradeJson).toJson(QJsonDocument::Compact));
                }

                QJsonObject snapshot = orderBooks[symbol].getOrderBookSnapshot();
                broadcastMessage(QJsonDocument(snapshot).toJson(QJsonDocument::Compact));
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

        for (auto& [symbol, book] : orderBooks) {
            double currentPrice = book.getLastPrice();
            double spread = max(0.05, currentPrice * 0.025);
            uniform_real_distribution<double> priceDist(0.05, spread);

            Order aiOrder;
            aiOrder.orderId = orderCounter++;
            aiOrder.symbolName = symbol;
            aiOrder.playerId = "AI";
            aiOrder.orderType = OrderType::Limit;
            aiOrder.quantity = static_cast<unsigned int>(quantityDist(engine));
            aiOrder.timestamp = time(nullptr);

            if (sideDist(engine) == 0) {
                aiOrder.orderSide = OrderSide::BUY;
                aiOrder.price = max(1.0, currentPrice - priceDist(engine));
            } else {
                aiOrder.orderSide = OrderSide::SELL;
                aiOrder.price = currentPrice + priceDist(engine);
            }

            vector<Trade> trades = book.addOrder(aiOrder);

            for (const auto& trade : trades) {
                portfolioManager.settleTrade(trade);
                broadcastPortfolioUpdateToPlayer(trade.buyerId);
                broadcastPortfolioUpdateToPlayer(trade.sellerId);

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
        if (playerId == "AI")
            return;

        for (auto it = clients.begin(); it != clients.end(); it++) {
            if (it.value() == playerId) {
                sendPortfolioUpdate(it.key(), playerId);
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
