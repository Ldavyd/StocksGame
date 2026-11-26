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
    double lastPrice;

    map<double, queue<Order>> asks;

    map<double, queue<Order>, greater<double>> bids;

public:
    OrderBook(): symbol(""), lastPrice(0.0){}
    OrderBook(string symbol, double initialPrice): symbol(symbol), lastPrice(initialPrice){}

    vector<Trade> addOrder(Order order);

    QJsonObject getOrderBookSnapshot(int maxDepth = 5);

    double getLastPrice() const;
    string getSymbol() const;
private:

    vector<Trade> matchLimitOrder(Order& order);
};

#endif // ORDERBOOK_H
