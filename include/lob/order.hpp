#pragma once

#include "lob/types.hpp"

namespace lob {

struct Order {
    OrderId id{0};
    Side side{Side::Buy};
    Price price{0};
    Quantity quantity{0};
    Timestamp timestamp{0};
};

struct Trade {
    OrderId maker_id{0};
    OrderId taker_id{0};
    Price price{0};
    Quantity quantity{0};
};

}  // namespace lob
