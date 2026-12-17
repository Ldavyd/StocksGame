#ifndef SERVERMANAGER_H
#define SERVERMANAGER_H

#include <QObject>
#include <QWebSocketServer>
#include <QWebSocket>
#include <QVariantList>
#include <QList>
#include <QStringList>
#include <TradeServer.h>

struct Server {
    int id;
    QString name;
    quint16 port;
    QString status;
    int remainingSeconds;
    int playerCount;
    QStringList symbols;
    TradeServer* tradeServerInstance = nullptr;
};

class ServerManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList servers READ servers NOTIFY serversChanged)
    Q_PROPERTY(quint16 lobbyPort READ lobbyPort CONSTANT)

public:
    explicit ServerManager(quint16 lobbyPort = 12345, QObject* parent = nullptr);
    ~ServerManager() override;

    QVariantList servers() const;

    quint16 lobbyPort() const {
        return currentLobbyPort;
    }

    Q_INVOKABLE void createServer(const QString& name,
                                  int startDelaySeconds,
                                  int durationSeconds,
                                  int symbolCount);
    Q_INVOKABLE void stopServer(int serverId);
signals:
    void serversChanged();

private slots:
    void onLobbyClientConnected();

private:
    QJsonArray buildServerListJson() const;
    void broadcastServerList() const;
    vector<pair<string, double>> generateRandomSymbols(int count) const;

    quint16 currentLobbyPort;
    quint16 nextMatchPort;
    int nextServerId;
    QWebSocketServer* currentLobbyServer;
    QList<QWebSocket*> currentLobbyClients;
    QList<Server> serversList;
};

#endif // SERVERMANAGER_H
