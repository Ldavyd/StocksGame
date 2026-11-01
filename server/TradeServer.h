#ifndef TRADESERVER_H
#define TRADESERVER_H

#include <QObject>
#include <QWebSocketServer>
#include <QWebSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>
#include <random>

#include <OrderBook.h>

using namespace std;

class TradeServer : public QObject {
    Q_OBJECT
public:
    explicit TradeServer(qint16 port, QObject *parent = nullptr): QObject(parent), orderBook("TECH"), orderCounter(1), lastPrice(50.0) {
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
        clients.append(client);
        qDebug() << "Uj kliens csatlakozott!\n";

        QJsonObject snapshot = orderBook.getOrderBookSnapshot();
        broadcastMessage(QJsonDocument(snapshot).toJson(QJsonDocument::Compact));

        connect(client, &QWebSocket::textMessageReceived, this, [this, client](const QString message){
            QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
            if (!doc.isObject())
                return;

            QJsonObject obj = doc.object();
            if (obj["action"].toString() == "ORDER") {
                Order order;
                order.orderId = orderCounter++;
                order.symbolName = "TECH";
                order.playerId = "Player_temp";
                order.orderType = OrderType::Limit;
                order.orderSide = (obj["side"].toString() == "BUY")? OrderSide::BUY : OrderSide::SELL;
                order.price = obj["price"].toDouble();
                order.quantity = static_cast<unsigned int>(obj["quantity"].toInt());
                order.timestamp = 1000;

                vector<Trade> trades = orderBook.addOrder(order);

                for (const auto& trade : trades) {
                    lastPrice = trade.price;
                    QJsonObject tradeJson;

                    tradeJson["type"] = "TRADE_OCCURED";
                    tradeJson["symbol"] = QString::fromStdString(trade.symbolName);
                    tradeJson["price"] = trade.price;
                    tradeJson["quantity"] = static_cast<int>(trade.quantity);

                    broadcastMessage(QJsonDocument(tradeJson).toJson(QJsonDocument::Compact));
                }

                QJsonObject snapshot = orderBook.getOrderBookSnapshot();
                broadcastMessage(QJsonDocument(snapshot).toJson(QJsonDocument::Compact));
            }

            QJsonObject response;
            response["status"] = "Order received";
            response["originalMessage"] = QJsonDocument::fromJson(message.toUtf8()).object();

            client->sendTextMessage(QJsonDocument(response).toJson(QJsonDocument::Compact));
        });

        connect(client, &QWebSocket::disconnected, this, [this, client](){
            clients.removeAll(client);
            client->deleteLater();
            qDebug() << "Kliens lecsatlakozott.\n";
        });
    }

    void simulateMarket() {
        static default_random_engine engine(time(nullptr));
        static uniform_real_distribution<double> priceDist(0.1,1.5);
        static uniform_int_distribution<int> quantityDist(1, 20);
        static uniform_int_distribution<int> sideDist(0,1);

        Order aiOrder;
        aiOrder.orderId = orderCounter++;
        aiOrder.symbolName = "TECH";
        aiOrder.playerId = "Ai";
        aiOrder.orderType = OrderType::Limit;
        aiOrder.quantity = static_cast<unsigned int>(quantityDist(engine));
        aiOrder.timestamp = time(nullptr);

        if (sideDist(engine) == 0) {
            aiOrder.orderSide = OrderSide::BUY;
            aiOrder.price = lastPrice - priceDist(engine);
        } else {
            aiOrder.orderSide = OrderSide::SELL;
            aiOrder.price = lastPrice + priceDist(engine);
        }

        vector<Trade> trades = orderBook.addOrder(aiOrder);

        for (const auto& trade : trades) {
            lastPrice = trade.price;
            QJsonObject tradeJson;

            tradeJson["type"] = "TRADE_OCCURED";
            tradeJson["symbol"] = QString::fromStdString(trade.symbolName);
            tradeJson["price"] = trade.price;
            tradeJson["quantity"] = static_cast<int>(trade.quantity);

            broadcastMessage(QJsonDocument(tradeJson).toJson(QJsonDocument::Compact));
        }

        QJsonObject snapshot = orderBook.getOrderBookSnapshot();
        broadcastMessage(QJsonDocument(snapshot).toJson(QJsonDocument::Compact));
    }
private:
    void broadcastMessage(const QString& message) {
        for (QWebSocket* client : as_const(clients)){
            client->sendTextMessage(message);
        }
    }

    double lastPrice;
    QWebSocketServer *server;
    QList<QWebSocket*> clients;
    unsigned long long orderCounter;
    OrderBook orderBook;
};

#endif // TRADESERVER_H
