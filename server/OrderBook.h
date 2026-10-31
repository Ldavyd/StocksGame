#ifndef ORDERBOOK_H
#define ORDERBOOK_H

#include <Order.h>

#include <string>
#include <map>
#include <queue>
#include <vector>

#include <QJsonObject>
#include <QJsonArray>

using namespace std;

class OrderBook {
private:
    string symbol;

    map<double, queue<Order>> asks;

    map<double, queue<Order>, greater<double>> bids;

public:
    OrderBook(string symbol): symbol(symbol) {}

    vector<Trade> addOrder(Order order);

    QJsonObject getOrderBookSnapshot(int maxDepth = 5);
private:

    vector<Trade> matchLimitOrder(Order& order);
};

#endif // ORDERBOOK_H
