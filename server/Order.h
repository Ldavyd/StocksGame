#ifndef ORDER_H
#define ORDER_H

#include <string>

using namespace std;

enum OrderType {
    Limit,
    Market
};

enum OrderSide {
    BUY,
    SELL
};

struct Order {
    unsigned long long orderId = 0;
    string symbolName = "";
    string playerId = "";
    OrderType orderType = OrderType::Limit;
    OrderSide orderSide = OrderSide::BUY;
    double price = 0.0;
    unsigned int quantity = 0;
    time_t timestamp = 0;
};

struct Trade {
    string symbolName = "";
    string sellerId = "";
    string buyerId = "";
    double price = 0.0;
    double buyerLimitPrice = 0.0;
    unsigned int quantity = 0;
    time_t timestamp = 0;
    bool isMarketTrade = false;
};

#endif // ORDER_H
