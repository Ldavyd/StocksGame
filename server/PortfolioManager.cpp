#include <PortfolioManager.h>
#include <iostream>
#include <qdebug.h>
#include <qlogging.h>

using namespace std;

void PortfolioManager::initPlayer(const string& playerId){
    if (playerId == "AI")
        return;

    if (players.find(playerId) == players.end()) {
        players[playerId] = PlayerProfile();
        qDebug() << "Uj jatekos regisztralva: " << playerId << " (1000$)\n";
    }
}

bool PortfolioManager::placeOrder(const string& playerId, const string& symbol, OrderSide side, double price, unsigned int quantity){
    if (playerId == "Ai")
        return true;

    if (players.find(playerId) == players.end())
        return false;

    auto& profile = players[playerId];

    if (side == OrderSide::BUY) {
        double required = price * quantity;
        if (profile.balance >= required) {
            profile.balance -= required;
            return true;
        }
        return false;
    } else {
        if (profile.holdings[symbol] >= quantity) {
            profile.holdings[symbol] -= quantity;
            return true;
        }
        return false;
    }
}

void PortfolioManager::settleTrade(const Trade& trade){
    double totalValue = trade.price * trade.quantity;

    if (trade.buyerId != "AI" && players.count(trade.buyerId)) {
        players[trade.buyerId].holdings[trade.symbolName] += trade.quantity;

        double refund = trade.buyerLimitPrice * trade.quantity - totalValue;
        if (refund > 0.0) {
            players[trade.buyerId].balance += refund;
        }
    }

    if (trade.sellerId != "AI" && players.count(trade.sellerId)) {
        players[trade.sellerId].balance += totalValue;
    }

    qDebug() << "Kotes elszamolva:" << trade.quantity << "db @" << trade.price << "$ |"
             << "Vevo:" << QString::fromStdString(trade.buyerId)
             << "| Elado:" << QString::fromStdString(trade.sellerId);
}

void PortfolioManager::profileStats(const string& playerId) {
    if (players.find(playerId) != players.end()) {
        qDebug() << "Jatekos:" << QString::fromStdString(playerId)
        << "Balance:" << players[playerId].balance;
    }
}

PlayerProfile PortfolioManager::getProfile(const string& playerId) {
    if (players.find(playerId) != players.end()) {
        return players[playerId];
    }
    return PlayerProfile();
}