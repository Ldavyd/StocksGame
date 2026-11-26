#include <OrderBook.h>

#include <algorithm>

using namespace std;

vector<Trade> OrderBook::addOrder(Order order) {
    vector<Trade> trades;

    if (order.orderType == OrderType::Limit) {
        trades = matchLimitOrder(order);
    }

    if (!trades.empty()) {
        lastPrice = trades.back().price;
    }

    return trades;
}

vector<Trade> OrderBook::matchLimitOrder(Order& order) {
    vector<Trade> trades;

    if (order.orderSide == OrderSide::BUY) {
        while(order.quantity && !asks.empty()) {
            auto BestAskIt = asks.begin();
            double askPrice = BestAskIt->first;

            if (askPrice > order.price) {
                break;
            }

            auto& askQueue = BestAskIt->second;

            if (askQueue.empty()) {
                asks.erase(BestAskIt);
                continue;
            }

            Order& firstAsk = askQueue.front();

            unsigned int tradeQuantity = min(firstAsk.quantity, order.quantity);

            Trade trade;
            trade.symbolName = symbol;
            trade.sellerId = firstAsk.playerId;
            trade.buyerId = order.playerId;
            trade.price = askPrice;
            trade.buyerLimitPrice = order.price;
            trade.quantity = tradeQuantity;
            trade.timestamp = max(firstAsk.timestamp, order.timestamp);

            trades.push_back(trade);

            order.quantity -= tradeQuantity;
            firstAsk.quantity -= tradeQuantity;

            if (firstAsk.quantity == 0) {
                askQueue.pop();
            }

            if (askQueue.empty()) {
                asks.erase(BestAskIt);
            }
        }

        if (order.quantity > 0) {
            bids[order.price].push(order);
        }
    } else {
        while(order.quantity && !bids.empty()) {
            auto BestBidIt = bids.begin();
            double bidPrice = BestBidIt->first;

            if (bidPrice < order.price) {
                break;
            }

            auto& bidQueue = BestBidIt->second;

            if (bidQueue.empty()) {
                bids.erase(BestBidIt);
                continue;
            }

            Order& firstBid = bidQueue.front();

            unsigned int tradeQuantity = min(firstBid.quantity, order.quantity);

            Trade trade;
            trade.symbolName = symbol;
            trade.sellerId = order.playerId;
            trade.buyerId = firstBid.playerId;
            trade.price = bidPrice;
            trade.buyerLimitPrice = firstBid.price;
            trade.quantity = tradeQuantity;
            trade.timestamp = max(firstBid.timestamp, order.timestamp);

            trades.push_back(trade);

            order.quantity -= tradeQuantity;
            firstBid.quantity -= tradeQuantity;

            if (firstBid.quantity == 0) {
                bidQueue.pop();
            }

            if (bidQueue.empty()) {
                bids.erase(BestBidIt);
            }
        }

        if (order.quantity > 0) {
            asks[order.price].push(order);
        }
    }

    return trades;
}


QJsonObject OrderBook::getOrderBookSnapshot(int maxDepth) {
    QJsonObject snapshot;
    QJsonArray asksArray;
    QJsonArray bidsArray;

    int count = 0;
    for (auto it = asks.begin(); it != asks.end() && count < maxDepth; it++) {
        QJsonObject level;
        level["price"] = it->first;

        unsigned int totalVolume = 0;
        queue<Order> tempQueue = it->second;
        while(!tempQueue.empty()) {
            totalVolume += tempQueue.front().quantity;
            tempQueue.pop();
        }

        level["volume"] = static_cast<int>(totalVolume);
        asksArray.append(level);
        count++;
    }

    count = 0;
    for (auto it = bids.begin(); it != bids.end() && count < maxDepth; it++) {
        QJsonObject level;
        level["price"] = it->first;

        unsigned int totalVolume = 0;
        queue<Order> tempQueue = it->second;
        while(!tempQueue.empty()) {
            totalVolume += tempQueue.front().quantity;
            tempQueue.pop();
        }

        level["volume"] = static_cast<int>(totalVolume);
        bidsArray.append(level);
        count++;
    }

    snapshot["type"] = "ORDER_BOOK_UPDATE";
    snapshot["symbol"] = QString::fromStdString(symbol);
    snapshot["asks"] = asksArray;
    snapshot["bids"] = bidsArray;
    snapshot["lastPrice"] = lastPrice;

    return snapshot;
}

double OrderBook::getLastPrice() const {
    return lastPrice;
}

string OrderBook::getSymbol() const {
    return symbol;
}
