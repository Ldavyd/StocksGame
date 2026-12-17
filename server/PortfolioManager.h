#ifndef PORFOLIOMANAGER_H
#define PORFOLIOMANAGER_H

#include <Order.h>
#include <string>
#include <map>

using namespace std;

struct PlayerProfile {
    double balance;
    map<string, unsigned int> holdings;
    map<string, unsigned int> tradedSymbols;
};

class PortfolioManager {
private:
    map<string, PlayerProfile> players;

public:
    void initPlayer(const string& playerId, double playerBalance = 1000.0);

    bool placeOrder(const string& playerId, const string& symbol, OrderType type, OrderSide side, double price, unsigned int quantity);

    void settleTrade(const Trade& trade);

    void profileStats(const string& playerId);

    void refundCanceledOrder(const Order& order);

    PlayerProfile getProfile(const std::string& playerId);

    string getMostTradedSymbol(const string& playerId) const;

    const map<string, PlayerProfile>& getAllPlayers() const {
        return players;
    }

};

#endif // PORFOLIOMANAGER_H
