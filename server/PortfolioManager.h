#ifndef PORFOLIOMANAGER_H
#define PORFOLIOMANAGER_H

#include <Order.h>
#include <string>
#include <map>

using namespace std;

struct PlayerProfile {
    double balance = 1000.0;
    map<string, unsigned int> holdings;
};

class PortfolioManager {
private:
    map<string, PlayerProfile> players;

public:
    void initPlayer(const string& playerId);

    bool placeOrder(const string& playerId, const string& symbol, OrderSide side, double price, unsigned int quantity);

    void settleTrade(const Trade& trade);

    void profileStats(const string& playerId);

    PlayerProfile getProfile(const std::string& playerId);
};

#endif // PORFOLIOMANAGER_H
