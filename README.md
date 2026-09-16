# limit-order-book-sim

C++ limit order book with price-time priority matching, a custom memory pool, and a lock-free SPSC order queue.

## What's here

- **Order book** (`OrderBook`): limit orders with immediate matching; bids highest-first, asks lowest-first; FIFO within a price level
- **Memory pool** (`MemoryPool<T>`): fixed-block free-list allocator used for resting orders
- **Lock-free queue** (`LockFreeQueue<T>`): single-producer / single-consumer ring buffer
- **Unit tests** (GoogleTest): matching, pool, and queue coverage
- **Benchmark** (`match_latency`): simple matching latency harness

## Layout

```
include/lob/     public headers (types, order, order_book, memory_pool, lock_free_queue)
src/             order book implementation
tests/           GoogleTest unit tests
bench/           latency benchmark
```

## Build

Requires CMake 3.16+ and a C++17 compiler (MSVC 2019+ works).

Install CMake if needed (`winget install Kitware.CMake`), then **open a new terminal** so `cmake` is on PATH.

**Windows (PowerShell) — recommended:** use the Visual Studio generator (no `nmake` required):

```powershell
# If reconfiguring after a failed NMake build, remove the old folder first:
# Remove-Item -Recurse -Force build

cmake -S . -B build -G "Visual Studio 16 2019" -A x64
cmake --build build --config Release
```

For VS 2022, use `-G "Visual Studio 17 2022" -A x64` instead.

## Test

```powershell
ctest --test-dir build -C Release --output-on-failure
# or:
.\build\tests\Release\lob_tests.exe
```

## Benchmark

```powershell
.\build\bench\Release\match_latency.exe [iterations]
```
