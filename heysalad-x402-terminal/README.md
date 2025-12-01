# HeySalad x402 Payment Terminal 🥗⚡

ESP32-S3 payment terminal for x402 USDC payments on Avalanche.

Based on the working `heysalad_xiao_g` architecture.

## Hardware

- **XIAO ESP32-S3 Sense** with PSRAM
- **Round Display GC9A01A** (240x240)
- **Buzzer** (optional, for audio feedback)
- **Boot Button** (trigger payments)

## Features

- 🎨 Round color display with animated UI
- 📱 QR code payments (scan with Core Wallet)
- 🔊 Audio feedback for payment events
- 📡 BLE for mobile app control
- 🌐 Web dashboard for management
- ⚡ x402 USDC payments on Avalanche

## Wiring (Same as heysalad_xiao_g)

| Component | ESP32-S3 Pin | Notes |
|-----------|--------------|-------|
| **Display (GC9A01A)** | | |
| DC | GPIO4 (D3) | Data/Command |
| CS | GPIO2 (D1) | Chip Select |
| BL | GPIO45 | Backlight |
| SCK | SCK | SPI Clock |
| MOSI | MOSI | SPI Data |
| **GPIO** | | |
| Button | GPIO0 | Boot button |
| LED | GPIO3 (D2) | Status LED |
| Buzzer | GPIO5 (D4) | Audio feedback |

## Quick Start

### Option A: WiFi Setup Portal (Recommended)

1. **Build & Upload** (no config needed):
```bash
cd heysalad-x402-terminal
pio run -t upload
pio run -t uploadfs
```

2. **Connect to Setup WiFi**:
   - Device creates AP: `HeySalad-Terminal`
   - Password: `heysalad123`
   - Display shows setup instructions

3. **Open Setup Page**:
   - Go to `http://192.168.4.1`
   - Scan and select your WiFi network
   - Configure API URL and Terminal ID
   - Click "Connect to WiFi"

4. **Device Reconnects**:
   - Automatically connects to your network
   - Access via `http://heysalad-pay.local` or IP shown on display

### Option B: Pre-configure in Code

Edit `include/config.h`:

```cpp
constexpr std::array<WifiNetwork, 3> WIFI_NETWORKS{{
    {"YOUR_WIFI_SSID", "YOUR_WIFI_PASSWORD"},
    // ...
}};

constexpr PaymentApiConfig PAYMENT_API{
    "https://YOUR_WORKER.YOUR_SUBDOMAIN.workers.dev",
    "your-terminal-001",
    5.00f,    // Default amount
    300000,   // 5 min timeout
    2000      // Poll interval
};
```

Then build and upload:
```bash
pio run -t upload
pio run -t uploadfs
```

## Usage

### Button Operation

1. **Press button** → Creates $5 USDC payment
2. **QR code appears** → Customer scans with Core Wallet
3. **Payment confirmed** → Success screen + sound
4. **Press button** → Return to idle

### Web Dashboard

Connect to `http://heysalad-pay.local` or the device IP:

- Create custom amount payments
- Monitor payment status
- View terminal status
- Configure settings

### BLE Control

Connect via BLE UART (Nordic UART Service):

```json
{"command": "create_payment", "amount": 10.00}
{"command": "cancel_payment"}
{"command": "set_amount", "amount": 25.00}
{"command": "get_status"}
```

## API Endpoints

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/` | GET | Web dashboard |
| `/api/status` | GET | Terminal status |
| `/api/payment/create` | POST | Create payment |
| `/api/payment/:id` | GET | Payment status |
| `/api/settings` | POST | Update settings |
| `/ws` | WS | Real-time updates |

## Display States

| State | Display | Description |
|-------|---------|-------------|
| Idle | Animated logo + amount | Ready for payment |
| Creating | Spinner | Creating payment |
| ShowingQR | QR code + amount | Waiting for scan |
| Polling | QR + timer | Checking status |
| Success | Green + checkmark | Payment complete |
| Failed | Red + message | Payment failed |
| Timeout | Orange + message | Payment expired |

## Tech Stack

- **MCU**: XIAO ESP32-S3 Sense
- **Display**: GC9A01A 240x240 Round
- **Framework**: Arduino + PlatformIO
- **Blockchain**: Avalanche C-Chain
- **Protocol**: x402
- **Asset**: USDC (6 decimals)

## License

MIT - Built for Hack2Build 2025 🚀
