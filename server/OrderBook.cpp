#include <OrderBook.h>

#include <algorithm>

using namespace std;

vector<Trade> OrderBook::addOrder(Order order) {
    vector<Trade> trades;

    if (order.orderType == OrderType::Limit) {
        trades = matchLimitOrder(order);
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