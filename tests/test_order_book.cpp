#include <gtest/gtest.h>

#include "lob/order_book.hpp"

using lob::OrderBook;
using lob::Price;
using lob::Quantity;
using lob::Side;

TEST(OrderBook, RestingOrdersUpdateBestBidAsk) {
    OrderBook book;

    book.add_order(Side::Buy, 100, 10);
    book.add_order(Side::Sell, 105, 5);

    EXPECT_EQ(book.best_bid(), Price{100});
    EXPECT_EQ(book.best_ask(), Price{105});
    EXPECT_EQ(book.bid_quantity_at(100), Quantity{10});
    EXPECT_EQ(book.ask_quantity_at(105), Quantity{5});
    EXPECT_EQ(book.order_count(), 2u);
}

TEST(OrderBook, PriceTimePriorityMatching) {
    OrderBook book;

    // Two sells at same price; earlier order has time priority.
    book.add_order(Side::Sell, 100, 3);  // id 1
    book.add_order(Side::Sell, 100, 4);  // id 2

    auto trades = book.add_order(Side::Buy, 100, 5);

    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[0].maker_id, 1u);
    EXPECT_EQ(trades[0].quantity, 3u);
    EXPECT_EQ(trades[0].price, 100);
    EXPECT_EQ(trades[1].maker_id, 2u);
    EXPECT_EQ(trades[1].quantity, 2u);
    EXPECT_EQ(trades[1].price, 100);

    EXPECT_EQ(book.ask_quantity_at(100), Quantity{2});
    EXPECT_EQ(book.order_count(), 1u);
}

TEST(OrderBook, PartialFillRestsRemainder) {
    OrderBook book;

    book.add_order(Side::Sell, 50, 4);
    auto trades = book.add_order(Side::Buy, 50, 10);

    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].quantity, 4u);
    EXPECT_EQ(book.best_bid(), Price{50});
    EXPECT_EQ(book.bid_quantity_at(50), Quantity{6});
    EXPECT_FALSE(book.best_ask().has_value());
}

TEST(OrderBook, CancelRemovesOrder) {
    OrderBook book;

    book.add_order(Side::Buy, 90, 7);  // id 1
    ASSERT_TRUE(book.cancel_order(1));
    EXPECT_EQ(book.order_count(), 0u);
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.cancel_order(1));
}

TEST(OrderBook, BetterPriceMatchesFirst) {
    OrderBook book;

    book.add_order(Side::Sell, 102, 2);  // worse
    book.add_order(Side::Sell, 100, 2);  // better for buyer

    auto trades = book.add_order(Side::Buy, 102, 2);

    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].price, 100);
    EXPECT_EQ(trades[0].quantity, 2u);
    EXPECT_EQ(book.best_ask(), Price{102});
}
