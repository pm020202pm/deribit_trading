# DeribitTrading

A minimal C++17 command‑line client for the [Deribit](https://www.deribit.com/) **Testnet** implementing authentication, market data (REST + WebSocket) and basic account / order management workflows.

> ✅ Focus: Clear, hackable example code (libcurl + nlohmann::json + websocketpp + Boost ASIO + OpenSSL).  
> ❗ Live trading is NOT enabled (base URL points to testnet). Review & harden before pointing at mainnet.

---

## Table of Contents
1. [Features](#features)  
2. [Tech Stack](#tech-stack)  
3. [Project Structure](#project-structure)  
4. [Quick Start](#quick-start)  
5. [Build Instructions](#build-instructions)  
6. [Environment Variables](#environment-variables)  
7. [Running the CLI](#running-the-cli)  
8. [CLI Menu Reference](#cli-menu-reference)  
9. [Implemented API Methods](#implemented-api-methods)  
10. [WebSocket Streaming](#websocket-streaming)  
11. [Sample Outputs](#sample-outputs)  
12. [Extending the Client](#extending-the-client)  
13. [Error Handling & Debugging](#error-handling--debugging)  
14. [Security Considerations](#security-considerations)  
15. [Potential Improvements / Roadmap](#potential-improvements--roadmap)  
16. [License](#license)

---

## Features

| Category          | Capability |
|-------------------|------------|
| Authentication    | OAuth2 client credentials (testnet) |
| Market Data (REST)| Instruments, Order Book (top levels), Ticker |
| Account           | Account summary (balance, equity, available funds) |
| Orders            | Place (buy/sell), List Open Orders, Cancel, Modify (cancel + replace) |
| WebSocket         | Live order book (10 levels), trades (raw), ticker (100ms) for multiple instruments |
| Formatting        | Pretty tabular console output |
| JSON Handling     | `nlohmann::json` parsing |
| Transport         | REST via libcurl, WebSocket via websocketpp + Boost ASIO TLS |

---

## Tech Stack

- C++17
- [libcurl](https://curl.se/libcurl/) – HTTP transport
- [nlohmann::json](https://github.com/nlohmann/json) – JSON serialization
- [websocketpp](https://github.com/zaphoyd/websocketpp) – WebSocket client
- Boost (system, thread) – required by websocketpp
- OpenSSL – TLS for WebSocket

---

## Project Structure

```
deribit_trading/
├── CMakeLists.txt
├── include/
│   └── deribit_api.h
├── src/
│   ├── auth.cpp              # Authentication (public/auth)
│   ├── deribit_api.cpp       # Public endpoints: instruments, ticker
│   ├── manageAccount.cpp     # Private: account summary
│   ├── manageOrders.cpp      # Private: order lifecycle
│   ├── webSocket.cpp         # Streaming subscriptions (public)
│   ├── main.cpp              # Interactive CLI
└── readme.md
```

---

## Quick Start

```bash
git clone https://github.com/pm020202pm/deribit_trading.git
cd deribit_trading
mkdir build && cd build
export CLIENT_ID=your_testnet_client_id
export CLIENT_SECRET=your_testnet_client_secret
cmake ..
make -j
./DeribitTrading
```

---

## Build Instructions

### Prerequisites (Debian / Ubuntu)

```bash
sudo apt update
sudo apt install -y build-essential cmake libcurl4-openssl-dev libboost-all-dev libssl-dev
```

(Repository assumes `nlohmann::json` header is vendored or already available; if missing: `sudo apt install nlohmann-json3-dev`.)

### macOS (Homebrew)

```bash
brew install cmake curl openssl boost nlohmann-json
# Ensure OpenSSL path is visible to CMake if needed:
# export OPENSSL_ROOT_DIR="$(brew --prefix openssl)"
```

### Windows (MSYS2 / vcpkg)
Install via vcpkg (not yet scripted in repo):
```
vcpkg install curl[openssl] boost-system boost-thread openssl nlohmann-json
```
Then configure:
```
cmake -B build -DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

---

## Environment Variables

| Variable       | Purpose                                   | Required |
|----------------|-------------------------------------------|----------|
| `CLIENT_ID`    | Deribit testnet API client id             | Yes      |
| `CLIENT_SECRET`| Deribit testnet API client secret         | Yes      |

Set them each shell session or put into a `.env` loader script.

---

## Running the CLI

After building:

```bash
./DeribitTrading
```

You will see an interactive menu:

```
=== Deribit API Menu ===
1. Place Order
2. Open Orders
3. Cancel Order
4. Modify Order
5. Account Summary
6. Market Data
7. WebSocket
8. Exit
Choose an option:
```

---

## CLI Menu Reference

| Option | Action | Notes |
|--------|--------|-------|
| 1 | Place Order | Limit / Market via `private/buy` or `private/sell` |
| 2 | Open Orders | Lists all open orders (no instrument filter) |
| 3 | Cancel Order | Cancel by `order_id` |
| 4 | Modify Order | Implemented as cancel + re-place with new size/price |
| 5 | Account Summary | Balance, Equity, Available funds |
| 6 | Market Data | Sub-menus: Order Book / Ticker / Instruments |
| 7 | WebSocket | Multi‑instrument subscription (book/trades/ticker) |
| 8 | Exit | Graceful shutdown |

---

## Implemented API Methods

### Public (REST)
- `public/auth` (OAuth2 — although named “public”, grants access token)
- `public/get_instruments`
- `public/ticker`
- `public/get_order_book`

### Private (REST)  
(Uses Bearer token in `Authorization` header.)
- `private/get_account_summary`
- `private/buy` / `private/sell`
- `private/get_open_orders`
- `private/cancel`

### WebSocket (Public Channels)
Subscribed patterns for each instrument:
- `book.{instrument}.none.10.100ms`  (Top 10 levels snapshot/delta)
- `trades.{instrument}.raw`          (Raw trades)
- `ticker.{instrument}.100ms`        (Ticker updates)

---

## WebSocket Streaming

Current implementation:
- TLS-enabled connection to `wss://test.deribit.com/ws/api/v2`
- Subscribes immediately on `open_handler`
- Simple `message_handler` printing fields when payload contains:
  ```
  params.data.change_id
  params.data.{asks,bids,instrument_name,timestamp}
  ```
- No persistence / incremental merge; output is raw JSON fragments.

Potential additions (see roadmap):
- Reconnect with backoff (skeleton `reconnect_websocket` exists but unused)
- Heartbeat pings
- Order book state reconstruction (apply deltas)

---

## Sample Outputs

### Authentication
```
✅ Authentication successful. Token: eyJhbGciOi...
```

### Placing an Order
```
------------------------------PLACE AN ORDER------------------------------
    Enter Instrument Name (e.g., BTC-PERPETUAL): BTC-PERPETUAL
    Enter Side (buy/sell): buy
    Enter Amount: 10
    Enter Price: 64325
    Enter 1 for limit order or 2 for market order: 1

        --------Order Placed Succesfully--------
--------------------------------------------------------------------------
```

### Order Book (Top 5)
```
Instrument: BTC-PERPETUAL
Last Price: 64290.50
Index Price: 64288.32
Best Bid: 64290.00 (150.0)
Best Ask: 64291.00 (130.0)

Order Book Depth (Top 5):
Bids           Amount          |   Asks           Amount
64290.00       150.00          |   64291.00       130.00
...
```

### WebSocket (Excerpt)
```
ASKS: [[64295.5,120],[64296.0,35]]
BIDS: [[64294.0,95],[64293.5,60]]
Instrument Name: BTC-PERPETUAL
Change Id: 348739203
Timestamp: 1734923492348
```

---

## Extending the Client

### Add a New REST Endpoint
1. Declare in `deribit_api.h` (e.g., `std::string getPosition(const std::string& instrument);`)
2. Implement in a new or existing `*.cpp`:
   - Build URL or JSON-RPC payload
   - Set headers (Bearer token for private)
   - Reuse `WriteCallback`
3. Expose in `main.cpp` menu.

### Example Template
```cpp
string DeribitAPI::getPositions(const string& currency) {
    CURL* curl = curl_easy_init();
    if (!curl) return "";
    string url = base_url + "private/get_positions";
    string payload = R"({"jsonrpc":"2.0","id":1,"method":"private/get_positions","params":{"currency":")" + currency + R"("}})";
    // ... (headers, perform, cleanup)
    return response;
}
```

### WebSocket Enhancements
- Maintain a map of order book state (`std::map<double,double>` bids/asks)
- Apply snapshot vs delta semantics
- Detect gaps via `change_id` sequences

---

## Error Handling & Debugging

| Layer | Current Approach | Improvement Ideas |
|-------|------------------|-------------------|
| CURL HTTP | Basic return code check | Add retry / exponential backoff |
| JSON Parsing | `try/catch` around `json::parse` | Validate required fields; structured error object |
| Authentication | Prints token to stdout | Avoid printing full token (security) |
| WebSocket | Minimal exception guard | Implement reconnect & ping/pong |
| Input | Direct `std::cin` | Validate numeric ranges / types |

Enable verbose CURL (commented in `auth.cpp`):
```cpp
curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);
```

---

## Disclaimer

This code is for educational purposes. It targets Deribit TESTNET by default.  
Use caution when adapting to mainnet; trading involves financial risk.