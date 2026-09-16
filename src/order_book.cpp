#include "lob/order_book.hpp"

#include <algorithm>
#include <utility>

namespace lob {

OrderBook::OrderBook(std::size_t pool_capacity) : pool_(pool_capacity) {}

std::vector<Trade> OrderBook::add_order(Side side, Price price, Quantity quantity) {
    if (quantity == 0) {
        return {};
    }

    BookOrder* incoming = pool_.allocate();
    incoming->order.id = next_id_++;
    incoming->order.side = side;
    incoming->order.price = price;
    incoming->order.quantity = quantity;
    incoming->order.timestamp = next_timestamp_++;

    std::vector<Trade> trades =
        (side == Side::Buy) ? match_buy(incoming) : match_sell(incoming);

    if (incoming->order.quantity > 0) {
        rest_order(incoming);
        orders_by_id_.emplace(incoming->order.id, incoming);
    } else {
        pool_.deallocate(incoming);
    }

    return trades;
}

bool OrderBook::cancel_order(OrderId id) {
    auto it = orders_by_id_.find(id);
    if (it == orders_by_id_.end()) {
        return false;
    }

    BookOrder* order = it->second;
    erase_from_level(order);
    orders_by_id_.erase(it);
    pool_.deallocate(order);
    return true;
}

std::optional<Price> OrderBook::best_bid() const {
    if (bids_.empty()) {
        return std::nullopt;
    }
    return bids_.begin()->first;
}

std::optional<Price> OrderBook::best_ask() const {
    if (asks_.empty()) {
        return std::nullopt;
    }
    return asks_.begin()->first;
}

Quantity OrderBook::bid_quantity_at(Price price) const {
    auto it = bids_.find(price);
    if (it == bids_.end()) {
        return 0;
    }
    return level_quantity(it->second);
}

Quantity OrderBook::ask_quantity_at(Price price) const {
    auto it = asks_.find(price);
    if (it == asks_.end()) {
        return 0;
    }
    return level_quantity(it->second);
}

std::vector<Trade> OrderBook::match_buy(BookOrder* incoming) {
    std::vector<Trade> trades;

    while (incoming->order.quantity > 0 && !asks_.empty()) {
        auto level_it = asks_.begin();
        if (level_it->first > incoming->order.price) {
            break;  // no more marketable asks
        }

        LevelQueue& level = level_it->second;
        while (incoming->order.quantity > 0 && !level.empty()) {
            BookOrder* resting = level.front();
            const Quantity fill =
                std::min(incoming->order.quantity, resting->order.quantity);

            trades.push_back(Trade{
                resting->order.id,
                incoming->order.id,
                resting->order.price,
                fill,
            });

            incoming->order.quantity -= fill;
            resting->order.quantity -= fill;

            if (resting->order.quantity == 0) {
                level.pop_front();
                orders_by_id_.erase(resting->order.id);
                pool_.deallocate(resting);
            }
        }

        if (level.empty()) {
            asks_.erase(level_it);
        }
    }

    return trades;
}

std::vector<Trade> OrderBook::match_sell(BookOrder* incoming) {
    std::vector<Trade> trades;

    while (incoming->order.quantity > 0 && !bids_.empty()) {
        auto level_it = bids_.begin();
        if (level_it->first < incoming->order.price) {
            break;  // no more marketable bids
        }

        LevelQueue& level = level_it->second;
        while (incoming->order.quantity > 0 && !level.empty()) {
            BookOrder* resting = level.front();
            const Quantity fill =
                std::min(incoming->order.quantity, resting->order.quantity);

            trades.push_back(Trade{
                resting->order.id,
                incoming->order.id,
                resting->order.price,
                fill,
            });

            incoming->order.quantity -= fill;
            resting->order.quantity -= fill;

            if (resting->order.quantity == 0) {
                level.pop_front();
                orders_by_id_.erase(resting->order.id);
                pool_.deallocate(resting);
            }
        }

        if (level.empty()) {
            bids_.erase(level_it);
        }
    }

    return trades;
}

void OrderBook::rest_order(BookOrder* order) {
    if (order->order.side == Side::Buy) {
        bids_[order->order.price].push_back(order);
    } else {
        asks_[order->order.price].push_back(order);
    }
}

void OrderBook::erase_from_level(BookOrder* order) {
    if (order->order.side == Side::Buy) {
        auto level_it = bids_.find(order->order.price);
        if (level_it == bids_.end()) {
            return;
        }
        auto& level = level_it->second;
        level.erase(std::remove(level.begin(), level.end(), order), level.end());
        if (level.empty()) {
            bids_.erase(level_it);
        }
    } else {
        auto level_it = asks_.find(order->order.price);
        if (level_it == asks_.end()) {
            return;
        }
        auto& level = level_it->second;
        level.erase(std::remove(level.begin(), level.end(), order), level.end());
        if (level.empty()) {
            asks_.erase(level_it);
        }
    }
}

Quantity OrderBook::level_quantity(const LevelQueue& level) const {
    Quantity total = 0;
    for (const BookOrder* order : level) {
        total += order->order.quantity;
    }
    return total;
}

}  // namespace lob
