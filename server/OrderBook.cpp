#include <OrderBook.h>

#include <algorithm>

using namespace std;

vector<Trade> OrderBook::addOrder(Order order) {
    vector<Trade> trades;

    if (order.orderType == OrderType::Limit) {
        trades = matchLimitOrder(order);
    } else if (order.orderType == OrderType::Market) {
        qDebug() << "matchMarketOrder Called\n";
        trades = matchMarketOrder(order);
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

            auto& askDeque = BestAskIt->second;

            if (askDeque.empty()) {
                asks.erase(BestAskIt);
                continue;
            }

            Order& firstAsk = askDeque.front();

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
                askDeque.pop_front();
            }

            if (askDeque.empty()) {
                asks.erase(BestAskIt);
            }
        }

        if (order.quantity > 0) {
            bids[order.price].push_back(order);
        }
    } else {
        while(order.quantity && !bids.empty()) {
            auto BestBidIt = bids.begin();
            double bidPrice = BestBidIt->first;

            if (bidPrice < order.price) {
                break;
            }

            auto& bidDeque = BestBidIt->second;

            if (bidDeque.empty()) {
                bids.erase(BestBidIt);
                continue;
            }

            Order& firstBid = bidDeque.front();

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
                bidDeque.pop_front();
            }

            if (bidDeque.empty()) {
                bids.erase(BestBidIt);
            }
        }

        if (order.quantity > 0) {
            asks[order.price].push_back(order);
        }
    }

    return trades;
}


vector<Trade> OrderBook::matchMarketOrder(Order& order) {
    vector<Trade> trades;

    if (order.orderSide == OrderSide::BUY) {
        qDebug() << "BUY: " << ((order.quantity && !asks.empty())?"true":"false") << "\n";
        while(order.quantity && !asks.empty()) {
            auto BestAskIt = asks.begin();
            double askPrice = BestAskIt->first;

            auto& askDeque = BestAskIt->second;

            if (askDeque.empty()) {
                qDebug() << "wtf\n";
                asks.erase(BestAskIt);
                continue;
            }

            Order& firstAsk = askDeque.front();

            unsigned int tradeQuantity = min(firstAsk.quantity, order.quantity);

            Trade trade;
            trade.symbolName = symbol;
            trade.sellerId = firstAsk.playerId;
            trade.buyerId = order.playerId;
            trade.price = askPrice;
            trade.buyerLimitPrice = order.price;
            trade.quantity = tradeQuantity;
            trade.timestamp = max(firstAsk.timestamp, order.timestamp);
            trade.isMarketTrade = true;

            qDebug() << "trade was added\n";
            trades.push_back(trade);

            order.quantity -= tradeQuantity;
            firstAsk.quantity -= tradeQuantity;

            if (firstAsk.quantity == 0) {
                askDeque.pop_front();
            }

            if (askDeque.empty()) {
                asks.erase(BestAskIt);
            }
        }
    } else {
        qDebug() << "SELL\n";
        while(order.quantity && !bids.empty()) {
            auto BestBidIt = bids.begin();
            double bidPrice = BestBidIt->first;

            auto& bidDeque = BestBidIt->second;

            if (bidDeque.empty()) {
                bids.erase(BestBidIt);
                continue;
            }

            Order& firstBid = bidDeque.front();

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
            qDebug() << "Trade Added\n";

            order.quantity -= tradeQuantity;
            firstBid.quantity -= tradeQuantity;

            if (firstBid.quantity == 0) {
                bidDeque.pop_front();
            }

            if (bidDeque.empty()) {
                bids.erase(BestBidIt);
            }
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
        deque<Order> orderDeque = it->second;
        while(!orderDeque.empty()) {
            totalVolume += orderDeque.front().quantity;
            orderDeque.pop_front();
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
        deque<Order> orderDeque = it->second;
        while(!orderDeque.empty()) {
            totalVolume += orderDeque.front().quantity;
            orderDeque.pop_front();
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

void OrderBook::calculateMarketBuy(int& buyQuantity, double& fullCost) const {
    fullCost = 0.0;
    if (buyQuantity <= 0) {
        buyQuantity = 0;
        return;
    }

    unsigned int remaining = static_cast<unsigned int>(buyQuantity);
    unsigned int fillQuantity = 0;

    for (const auto& [askPrice, askDeque] : asks) {
        if (remaining == 0)
            break;

        for (const auto& order : askDeque) {
            if (remaining == 0)
                break;
            unsigned int take = min(remaining, order.quantity);
            fullCost += askPrice * take;
            remaining -= take;
            fillQuantity += take;
        }
    }
    buyQuantity = static_cast<int>(fillQuantity);
}

unsigned int OrderBook::getAvailableBids(unsigned int requestedQuantity) const {
    unsigned int available = 0;
    for (const auto& [bidPrice, bidDeque] : bids) {
        if (available >= requestedQuantity) break;

        deque<Order> deque = bidDeque;
        while (!deque.empty() && available < requestedQuantity) {
            unsigned int take = min(requestedQuantity - available, deque.front().quantity);
            available += take;
            deque.pop_front();
        }
    }
    return available;
}

bool OrderBook::cancelOrder(unsigned long long orderId, const string& playerId, Order& cancelOrder) {
    for (auto bidsIt = bids.begin(); bidsIt != bids.end(); ++bidsIt) {
        auto& orderDeque = bidsIt->second;
        auto it = find_if(orderDeque.begin(), orderDeque.end(), [&](const Order& order) {
            return order.orderId == orderId && order.playerId == playerId;
        });

        if (it != orderDeque.end()) {
            cancelOrder = *it;
            orderDeque.erase(it);
            if (orderDeque.empty()) {
                bids.erase(bidsIt);
            }
            return true;
        }
    }

    for (auto asksIt = asks.begin(); asksIt != asks.end(); ++asksIt) {
        auto& orderDeque = asksIt->second;
        auto it = find_if(orderDeque.begin(), orderDeque.end(), [&](const Order& order) {
            return order.orderId == orderId && order.playerId == playerId;
        });

        if (it != orderDeque.end()) {
            cancelOrder = *it;
            orderDeque.erase(it);
            if (orderDeque.empty()) {
                asks.erase(asksIt);
            }
            return true;
        }
    }

    return false;
}

vector<Order> OrderBook::getPlayerOpenOrders(const string& playerId) const {
    vector<Order> result;

    for (const auto& [price, orderDeque] : asks) {
        for (const auto& order : orderDeque) {
            if (order.playerId == playerId) {
                result.push_back(order);
            }
        }
    }

    for (const auto& [price, orderDeque] : bids) {
        for (const auto& order : orderDeque) {
            if (order.playerId == playerId) {
                result.push_back(order);
            }
        }
    }

    return result;
}

double OrderBook::getLastPrice() const {
    return lastPrice;
}

string OrderBook::getSymbol() const {
    return symbol;
}
