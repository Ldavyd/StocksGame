#include <ServerManager.h>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QVariantMap>
#include <QDebug>
#include <algorithm>

using namespace std;

ServerManager::ServerManager(quint16 lobbyPort, QObject* parent)
    : QObject(parent),
    currentLobbyPort(lobbyPort),
    nextMatchPort(lobbyPort + 1),
    nextServerId(1)
{
    currentLobbyServer = new QWebSocketServer("StockGame Lobby", QWebSocketServer::NonSecureMode, this);
    if (currentLobbyServer->listen(QHostAddress::Any, currentLobbyPort)) {
        qDebug() << "[LOBBY] Fomenu szerver elindult a" << currentLobbyPort << "porton.";
        connect(currentLobbyServer, &QWebSocketServer::newConnection,
                this, &ServerManager::onLobbyClientConnected);
    } else {
        qDebug() << "[LOBBY HIBA]" << currentLobbyServer->errorString();
    }
}

ServerManager::~ServerManager() {
    for (auto& entry : serversList) {
        if (entry.tradeServerInstance) {
            delete entry.tradeServerInstance;
            entry.tradeServerInstance = nullptr;
        }
    }
}

QVariantList ServerManager::servers() const {
    QVariantList list;
    for (const auto& server : serversList) {
        QVariantMap map;
        map["id"] = server.id;
        map["name"] = server.name;
        map["port"] = server.port;
        map["status"] = server.status;
        map["remainingSeconds"] = server.remainingSeconds;
        map["playerCount"] = server.playerCount;
        map["symbolsText"] = server.symbols.join(", ");
        list.append(map);
    }
    return list;
}

void ServerManager::createServer(const QString& name,
                                 int startDelaySeconds,
                                 int durationSeconds,
                                 int symbolCount)
{
    QString cleanName = name.trimmed().isEmpty() ? QString("Tőzsde #%1").arg(nextServerId) : name.trimmed();

    vector<pair<string, double>> generated = generateRandomSymbols(symbolCount);

    QStringList symbolNames;
    for (const auto& [symbol, price] : generated) {
        symbolNames.append(QString::fromStdString(symbol));
    }

    quint16 assignedPort = nextMatchPort++;
    int serverId = nextServerId++;

    TradeServer* matchServer = new TradeServer(
        assignedPort,
        cleanName,
        generated,
        startDelaySeconds,
        durationSeconds,
        this
    );

    Server serverEntry;
    serverEntry.id = serverId;
    serverEntry.name = cleanName;
    serverEntry.port = assignedPort;
    serverEntry.status = matchServer->statusString();
    serverEntry.remainingSeconds = matchServer->getRemainingSeconds();
    serverEntry.playerCount = 0;
    serverEntry.symbols = symbolNames;
    serverEntry.tradeServerInstance = matchServer;

    serversList.append(serverEntry);

    connect(matchServer, &TradeServer::matchUpdated, this,
            [this](quint16 port, const QString& status, int remaining, int players) {
                for (auto& server : serversList) {
                    if (server.port == port) {
                        server.status = status;
                        server.remainingSeconds = remaining;
                        server.playerCount = players;
                        break;
                    }
                }
                emit serversChanged();
                broadcastServerList();
            });

    connect(matchServer, &TradeServer::matchFinished, this, [this](quint16 port) {
        for (int i = 0; i < serversList.size(); ++i) {
            if (serversList[i].port == port) {
                if (serversList[i].tradeServerInstance) {
                    serversList[i].tradeServerInstance->deleteLater();
                    serversList[i].tradeServerInstance = nullptr;
                }
                serversList.removeAt(i);
                break;
            }
        }
        emit serversChanged();
        broadcastServerList();
    });

    emit serversChanged();
    broadcastServerList();
}

void ServerManager::stopServer(int serverId) {
    for (int i = 0; i < serversList.size(); ++i) {
        if (serversList[i].id == serverId) {
            if (serversList[i].tradeServerInstance) {
                serversList[i].tradeServerInstance->stopServer();
            } else {
                serversList.removeAt(i);
                emit serversChanged();
                broadcastServerList();
            }
            return;
        }
    }
}

void ServerManager::onLobbyClientConnected() {
    QWebSocket* client = currentLobbyServer->nextPendingConnection();
    currentLobbyClients.append(client);

    QJsonObject msg;
    msg["type"] = "SERVER_LIST";
    msg["servers"] = buildServerListJson();
    client->sendTextMessage(QJsonDocument(msg).toJson(QJsonDocument::Compact));

    connect(client, &QWebSocket::disconnected, this, [this, client]() {
        currentLobbyClients.removeAll(client);
        client->deleteLater();
    });
}

QJsonArray ServerManager::buildServerListJson() const {
    QJsonArray arr;
    for (const auto& server : serversList) {
        if (server.status == "FINISHED") continue;
        QJsonObject obj;
        obj["id"] = server.id;
        obj["name"] = server.name;
        obj["port"] = server.port;
        obj["status"] = server.status;
        obj["remainingSeconds"] = server.remainingSeconds;
        obj["playerCount"] = server.playerCount;
        obj["symbols"] = server.symbols.join(", ");
        arr.append(obj);
    }
    return arr;
}

void ServerManager::broadcastServerList() const {
    QJsonObject message;
    message["type"] = "SERVER_LIST";
    message["servers"] = buildServerListJson();
    QString payload = QJsonDocument(message).toJson(QJsonDocument::Compact);

    for (QWebSocket* client : currentLobbyClients) {
        client->sendTextMessage(payload);
    }
}

vector<pair<string, double>> ServerManager::generateRandomSymbols(int count) const {
    QStringList symbolPool = { "TECH", "BIO", "ENERGY", "AERO", "FIN", "AUTO", "SOLAR", "CYBER", "FOOD", "MINING" };

    static default_random_engine engine(time(nullptr));
    static uniform_int_distribution<int> symbolSwapper(0, symbolPool.size() - 1);
    static uniform_real_distribution<double> startPrice(40.0, 150.00);

    for (int i = symbolPool.size() - 1; i > 0; --i) {
        int j = symbolSwapper(engine);
        symbolPool.swapItemsAt(i, j);
    }

    vector<pair<string, double>> finalSymbols;
    int actualCount = std::min(count, static_cast<int>(symbolPool.size()));

    for (int i = 0; i < actualCount; ++i) {
        finalSymbols.emplace_back(symbolPool[i].toStdString(), startPrice(engine));
    }

    return finalSymbols;
}