#pragma once

#include <cstdint>

namespace lob {

enum class Side : std::uint8_t { Buy = 0, Sell = 1 };

using OrderId = std::uint64_t;
using Price = std::int64_t;      // integer ticks; avoids floating point
using Quantity = std::uint64_t;
using Timestamp = std::uint64_t; // monotonic sequence / time priority key

}  // namespace lob
