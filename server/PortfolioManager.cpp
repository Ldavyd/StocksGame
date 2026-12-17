#include <PortfolioManager.h>
#include <iostream>
#include <qdebug.h>
#include <qlogging.h>

using namespace std;

void PortfolioManager::initPlayer(const string& playerId, double playerBalance){
    if (playerId == "TradeAgent" || playerBalance < 0.0)
        return;

    if (players.find(playerId) == players.end()) {
        players[playerId] = PlayerProfile();
        players[playerId].balance = playerBalance;
        qDebug() << "Uj jatekos regisztralva: " << playerId << " (" << playerBalance << "$)\n";
    }
}

bool PortfolioManager::placeOrder(const string& playerId, const string& symbol, OrderType type, OrderSide side, double price, unsigned int quantity){
    if (playerId == "TradeAgent")
        return true;

    if (players.find(playerId) == players.end())
        return false;

    auto& profile = players[playerId];

    if (side == OrderSide::BUY) {
        double required = (type == OrderType::Market)? price : price * quantity;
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

    if (trade.buyerId != "TradeAgent" && players.count(trade.buyerId)) {
        qDebug() << trade.buyerId << " bought " << trade.quantity << " " << trade.symbolName << "\n";
        players[trade.buyerId].holdings[trade.symbolName] += trade.quantity;
        players[trade.buyerId].tradedSymbols[trade.symbolName] += trade.quantity;

        qDebug() << trade.buyerId << " has " << players[trade.buyerId].holdings[trade.symbolName] << " " << trade.symbolName << "\n";

        if (!trade.isMarketTrade) {
            double refund = trade.buyerLimitPrice * trade.quantity - totalValue;
            if (refund > 0.0) {
                players[trade.buyerId].balance += refund;
            }
        }
    }

    if (trade.sellerId != "TradeAgent" && players.count(trade.sellerId)) {
        players[trade.sellerId].balance += totalValue;
        players[trade.sellerId].tradedSymbols[trade.symbolName] += trade.quantity;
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

void PortfolioManager::refundCanceledOrder(const Order& order) {
    if (order.playerId == "TradeAgent" || players.find(order.playerId) == players.end()) {
        return;
    }

    auto& profile = players[order.playerId];

    if (order.orderSide == OrderSide::BUY) {
        double refund = order.price * order.quantity;
        profile.balance = profile.balance + refund;
    } else {
        profile.holdings[order.symbolName] += order.quantity;
    }

    qDebug() << "[REFUND] Megbizas visszavonva (#" << order.orderId << "):"
             << QString::fromStdString(order.playerId) << "visszakapta a fedezetet.";
}

PlayerProfile PortfolioManager::getProfile(const string& playerId) {
    if (players.find(playerId) != players.end()) {
        return players[playerId];
    }
    return PlayerProfile();
}

string PortfolioManager::getMostTradedSymbol(const string& playerId) const {
    auto it = players.find(playerId);

    if (it == players.end() || it->second.tradedSymbols.empty()) {
        return "None";
    }
    string favouriteSymbol = "None";
    unsigned int tradedTimes = 0;

    for (const auto& [symbol, tradeTimes] : it->second.tradedSymbols) {
        if (tradeTimes > tradedTimes) {
            tradedTimes = tradeTimes;
            favouriteSymbol = symbol;
        }
    }
    return favouriteSymbol;
}