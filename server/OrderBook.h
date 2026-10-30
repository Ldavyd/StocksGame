#ifndef ORDERBOOK_H
#define ORDERBOOK_H

#include <Order.h>

#include <string>
#include <map>
#include <queue>
#include <vector>

using namespace std;

class OrderBook {
private:
    string symbol;

    map<double, queue<Order>> asks;

    map<double, queue<Order>, greater<double>> bids;

public:
    OrderBook(string symbol): symbol(symbol) {}

    vector<Trade> addOrder(Order order);
private:

    vector<Trade> matchLimitOrder(Order& order);
};

#endif // ORDERBOOK_H
