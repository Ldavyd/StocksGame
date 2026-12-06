#ifndef ORDERBOOK_H
#define ORDERBOOK_H

#include <Order.h>

#include <string>
#include <map>
#include <deque>
#include <vector>

#include <QJsonObject>
#include <QJsonArray>

using namespace std;

class OrderBook {
private:
    string symbol;
    double lastPrice;

    map<double, deque<Order>> asks;

    map<double, deque<Order>, greater<double>> bids;

public:
    OrderBook(): symbol(""), lastPrice(0.0){}
    OrderBook(string symbol, double initialPrice): symbol(symbol), lastPrice(initialPrice){}

    vector<Trade> addOrder(Order order);

    QJsonObject getOrderBookSnapshot(int maxDepth = 5);
    void calculateMarketBuy(int& buyQuantity, double& fullCost) const;
    unsigned int getAvailableBids(unsigned int requestedQuantity) const;
    bool cancelOrder(unsigned long long orderId, const string& playerId, Order& cancelOrder);
    vector<Order> getPlayerOpenOrders(const string& playerId) const;


    double getLastPrice() const;
    string getSymbol() const;
private:

    vector<Trade> matchLimitOrder(Order& order);
    vector<Trade> matchMarketOrder(Order& order);
};

#endif // ORDERBOOK_H
