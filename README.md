# StocksGame

A real-time multiplayer stock market simulation game built with **C++17** and **Qt 6 (QML / WebSockets)**. Players compete in timed matches against each other and automated market agents using a custom price-time priority order book.

## Features

- **Lobby & isolated match servers:** Central lobby server spawns independent `TradeServer` rooms with configurable symbols, duration, and starting balance.
- **Custom order book & portfolio engine:** Limit and market orders, partial fills, order cancellation/refunds, and upfront balance/holdings checks.
- **Simulated market & news:** Automated `TradeAgent` bots provide liquidity, driven by target prices and decaying sentiment from `news_template.json`.
- **QML client:** Order book view, open limit orders, color-coded news feed, match results screen, and a dynamic Qt Quick Canvas price chart (last 60 trades).

## Requirements

- **Qt 6** (Core, Gui, Qml, Quick, Network, WebSockets) — tested with Qt `6.11.0` MinGW 64-bit
- **C++17 compiler** (MinGW or MSVC on Windows)
- **CMake 3.16+** and **Ninja**

## Build for Windows

```
git clone [https://github.com/Ldavyd/StocksGame.git](https://github.com/Ldavyd/StocksGame.git)
cd StocksGame

# Add Qt, MinGW, and Ninja to PATH if not already configured
$env:PATH = "C:\Qt\6.11.0\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\Ninja;$env:PATH"

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:/Qt/6.11.0/mingw_64"
cmake --build build
```
