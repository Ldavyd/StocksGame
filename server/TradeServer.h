#ifndef TRADESERVER_H
#define TRADESERVER_H

#include <QObject>
#include <QWebSocketServer>
#include <QWebSocket>
#include <QJsonDocument>
#include <QJsonObject>

#include "OrderBook.h"

class TradeServer : public QObject {
    Q_OBJECT
public:
    explicit TradeServer(qint16 port, QObject *parent = nullptr): QObject(parent), orderBook("TECH"), orderCounter(1){
        server = new QWebSocketServer("QtStocksGame server", QWebSocketServer::NonSecureMode, this);
        if (server->listen(QHostAddress::Any, port)) {
            qDebug() << "Szerver fut a " << port << " porton.\n";
            connect(server, &QWebSocketServer::newConnection, this, &TradeServer::onNewConnection);
        }
    }

private slots:
    void onNewConnection() {
        QWebSocket* client = server->nextPendingConnection();
        clients.append(client);
        qDebug() << "Uj kliens csatlakozott!\n";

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

                std::vector<Trade> trades = orderBook.addOrder(order);

                for (const auto& trade : trades) {
                    QJsonObject tradeJson;

                    tradeJson["type"] = "TRADE_OCCURED";
                    tradeJson["symbol"] = QString::fromStdString(trade.symbolName);
                    tradeJson["price"] = trade.price;
                    tradeJson["quantity"] = static_cast<int>(trade.quantity);

                    broadcastMessage(QJsonDocument(tradeJson).toJson(QJsonDocument::Compact));
                }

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
private:
    void broadcastMessage(const QString& message) {
        for (QWebSocket* client : std::as_const(clients)){
            client->sendTextMessage(message);
        }
    }

    QWebSocketServer *server;
    QList<QWebSocket*> clients;
    unsigned long long orderCounter;
    OrderBook orderBook;
};

#endif // TRADESERVER_H
