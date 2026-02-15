# Sally + x402: AI Agents with Programmable Money 🥗⚡

**Two Hackathon Projects in One Repository**

1. **Sally with Tempo** (Canteen x Tempo Hackathon - Track 3: Agentic Commerce)
2. **x402 Finance Agent** (Hack2Build 2025 - AI-Powered Financial Agents)

---

## 🎯 Project 1: Sally with Tempo Blockchain

**Canteen x Tempo Hackathon Submission - Track 3: Agentic Commerce**

### What We Built

Sally is an AI shopping agent that autonomously shops for groceries at UK supermarkets (Tesco, Sainsbury's, ASDA, Ocado, Waitrose, Morrisons), now powered by **Tempo blockchain's programmable stablecoin payments**.

**Key Innovation**: AI agents with programmable money for autonomous commerce

### Why It's Perfect for Track 3

- ✅ **Real AI Agent** - Sally actually shops autonomously (not a demo)
- ✅ **Real Users** - Sally Mobile in TestFlight with active testers
- ✅ **Real Commerce** - Actual grocery shopping at UK supermarkets
- ✅ **Tempo Integration** - Instant wallet provisioning + programmable spending limits
- ✅ **Sub-second Settlement** - Matches our autonomous shopping speed

### Tempo Features

1. **Instant Wallet Provisioning** (<30 seconds, no KYC)
2. **Programmable Spending Limits** (per-transaction, daily, weekly, monthly)
3. **Sub-Second Settlement** (<1 second payment finality)
4. **Gasless Transactions** (HeySalad sponsors gas fees)
5. **Fleet Management** (Track 100+ Sally agents simultaneously)

### How Sally + Tempo Works

```
1. User creates meal plan in Sally Mobile app (React Native/Expo)
2. Sally generates grocery list using GPT-4o
3. User sets spending limit ($50 per transaction)
4. Sally creates instant Tempo wallet (<30s)
5. Sally autonomously shops at Tesco (Browserless automation)
6. Sally pays with Tempo USDC (<1s settlement)
7. Order confirmed on Tempo blockchain
```

### Performance Metrics

| Metric | Target | Achieved |
|--------|--------|----------|
| Wallet Creation | <30s | ✅ <30s |
| Payment Settlement | <1s | ✅ Sub-second |
| Spending Limits | Real-time | ✅ Real-time |
| Gas Sponsorship | 100% | ✅ 100% |
| Product Matching | 90%+ | ✅ 95%+ |
| Success Rate | 85%+ | ✅ 90%+ |

### Sally + Tempo Quick Links

- 📝 [Full Hackathon Submission](./TEMPO_HACKATHON_SUBMISSION.md)
- 🎬 [Demo Video](#) (Coming soon)
- 📱 [TestFlight Link](#) (Coming soon)
- 💻 [Tempo Integration Code](../sally-api/src/services/tempoPaymentService.ts)
- 📱 [Sally Mobile App](../sally-mobile/)
- ⚙️ [Sally API Backend](../sally-api/)

### Sally + Tempo Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                     Sally Mobile App                         │
│  (React Native/Expo - TestFlight)                           │
│                                                              │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐     │
│  │ Meal Planning│  │ Tempo Wallet │  │  Shopping    │     │
│  │   (GPT-4o)   │  │  Management  │  │   Progress   │     │
│  └──────────────┘  └──────────────┘  └──────────────┘     │
└─────────────────────────────────────────────────────────────┘
                            │
                            ↓ HTTPS
┌─────────────────────────────────────────────────────────────┐
│                    Sally API (Cloudflare Workers)            │
│                                                              │
│  ┌──────────────────────────────────────────────────────┐  │
│  │         Tempo Payment Service ✅                      │  │
│  │  • createAgentWallet() - Instant provisioning        │  │
│  │  • payMerchant() - Sub-second settlement             │  │
│  │  • sponsorUserFees() - Gasless transactions          │  │
│  │  • getBalance() - Real-time balance                  │  │
│  │  • updateSpendingLimits() - Programmable controls    │  │
│  │  • getFleetStatistics() - 100+ agents tracking       │  │
│  └──────────────────────────────────────────────────────┘  │
│                            │                                 │
│  ┌──────────────────────────────────────────────────────┐  │
│  │    Autonomous Shopping Service ✅                     │  │
│  │  • startShoppingSessionWithTempo()                   │  │
│  │  • completeShoppingWithTempo()                       │  │
│  │  • Stripe fallback support                           │  │
│  └──────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────┘
                            │
                ┌───────────┴───────────┐
                ↓                       ↓
┌──────────────────────────┐  ┌──────────────────────────┐
│   Tempo Blockchain       │  │  Enhanced Shopping Agent │
│                          │  │  (Browserless + Tavily)  │
│  • Instant wallets ✅    │  │                          │
│  • Sub-second settlement │  │  • Store automation      │
│  • Programmable limits ✅│  │  • Product matching      │
│  • Gasless transactions ✅│  │  • Multi-store support   │
└──────────────────────────┘  └──────────────────────────┘
```

---

## 🔗 Project 2: x402 Finance Agent

**Hack2Build 2025 - AI-Powered Financial Agents**

---

## 🔗 Original x402 Work

### What is x402?

x402 revives HTTP's `402 Payment Required` status code for machine-to-machine micropayments. When an AI agent or client calls an API:

1. Server returns `402 Payment Required` with payment details
2. Client signs a USDC payment on-chain
3. Server verifies payment, returns the resource
4. **No accounts, no API keys, no subscriptions**

## Features

- 🔗 **x402 Protocol** - Native HTTP 402 payment flow
- ⛓️ **Avalanche C-Chain** - Fast, low-cost USDC payments
- 🤖 **AI Agent** - GPT-4o powered financial assistant
- 📊 **AI Metering** - Track token costs per request
- 📱 **ESP32 Terminal** - QR code payments for physical POS
- 💰 **0xGasless** - Gasless transactions via facilitator

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                   x402 Finance Agent                         │
├─────────────────────────────────────────────────────────────┤
│                                                              │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐         │
│  │  Terminal   │  │   Chat AI   │  │  x402 API   │         │
│  │    API      │  │   (GPT-4o)  │  │  Protected  │         │
│  └──────┬──────┘  └──────┬──────┘  └──────┬──────┘         │
│         │                │                │                 │
│         └────────────────┼────────────────┘                 │
│                          │                                  │
│  ┌───────────────────────┴───────────────────────┐         │
│  │              x402 Payment Layer               │         │
│  │  • Payment Request Generation                 │         │
│  │  • QR Code for Terminal                       │         │
│  │  • 0xGasless Facilitator Integration          │         │
│  │  • On-chain Verification                      │         │
│  └───────────────────────────────────────────────┘         │
│                          │                                  │
│  ┌───────────────────────┴───────────────────────┐         │
│  │              AI Metering Layer                │         │
│  │  • Token Usage Tracking                       │         │
│  │  • Cost Calculation                           │         │
│  │  • Usage Reports                              │         │
│  └───────────────────────────────────────────────┘         │
│                          │                                  │
│  ┌───────────────────────┴───────────────────────┐         │
│  │              Data Layer (D1 + KV)             │         │
│  └───────────────────────────────────────────────┘         │
│                                                              │
└─────────────────────────────────────────────────────────────┘
                           │
                           ▼
┌─────────────────────────────────────────────────────────────┐
│                    Avalanche C-Chain                         │
│  • USDC Contract: 0xB97EF9Ef8734C71904D8002F8b6Bc66Dd9c48a6E │
│  • 0xGasless x402 Facilitator                                │
└─────────────────────────────────────────────────────────────┘
```

## API Endpoints

### Terminal API (for ESP32)

```bash
# Create payment request
POST /api/terminal/create-payment
{
  "amount": 5.00,
  "description": "Coffee",
  "terminal_id": "esp32-001"
}

# Check payment status (poll this)
GET /api/terminal/payment/:id

# Verify payment with X-PAYMENT header
POST /api/terminal/verify/:id
```

### Chat API

```bash
# AI chat
POST /api/chat
{
  "message": "Create a $10 payment for lunch",
  "wallet_address": "0x..."
}
```

### Wallet API

```bash
# Get USDC balance
GET /api/wallet/0x.../balance
```

### x402 Protected Endpoint

```bash
# First request returns 402
GET /api/premium/data
# Response: 402 Payment Required

# Second request with payment
GET /api/premium/data
X-Payment: <base64 encoded payment>
# Response: 200 OK with data
```

## Setup

### 1. Install dependencies

```bash
cd x402-finance-agent
npm install
```

### 2. Create D1 database

```bash
npm run db:create
# Update wrangler.toml with the database_id
```

### 3. Create KV namespace

```bash
npm run kv:create
# Update wrangler.toml with the KV id
```

### 4. Run migrations

```bash
npm run db:migrate:local
npm run db:seed:local
```

### 5. Set secrets

```bash
wrangler secret put OPENAI_API_KEY
wrangler secret put PRIVATE_KEY  # Agent wallet for x402 payments
wrangler secret put ADMIN_API_KEY
```

### 6. Update wallet address

Edit `wrangler.toml` and set `HEYSALAD_WALLET` to your receiving wallet.

### 7. Run locally

```bash
npm run dev
```

### 8. Deploy

```bash
npm run deploy
```

## ESP32 Terminal Integration

The terminal creates a payment, displays a QR code, and polls for completion:

```cpp
// 1. Create payment
POST /api/terminal/create-payment
-> Returns { qr_data, payment_id, expires_at }

// 2. Display QR code on screen
displayQR(qr_data);

// 3. Poll for payment (every 2 seconds)
while (!paid && !expired) {
  GET /api/terminal/payment/{payment_id}
  if (status == "completed") {
    showSuccess();
    break;
  }
  delay(2000);
}
```

## x402 Payment Flow

```
Customer                    Terminal                    Agent                    Avalanche
   │                           │                          │                          │
   │    Scan QR Code           │                          │                          │
   │◄──────────────────────────│                          │                          │
   │                           │                          │                          │
   │    Sign Payment           │                          │                          │
   │────────────────────────────────────────────────────────────────────────────────►│
   │                           │                          │                          │
   │                           │    Poll Status           │                          │
   │                           │─────────────────────────►│                          │
   │                           │                          │    Verify on-chain       │
   │                           │                          │─────────────────────────►│
   │                           │                          │◄─────────────────────────│
   │                           │◄─────────────────────────│                          │
   │                           │    Payment Confirmed!    │                          │
   │                           │                          │                          │
```

## Tech Stack

- **Runtime**: Cloudflare Workers
- **Database**: Cloudflare D1 (SQLite)
- **Cache**: Cloudflare KV
- **AI**: OpenAI GPT-4o
- **Blockchain**: Avalanche C-Chain
- **x402**: 0xGasless Facilitator
- **Asset**: USDC (6 decimals)

## Hackathon Track

**AI-Powered Financial Agents (x402)** - Building autonomous payment agents that can:
- Accept payments via x402 protocol
- Pay for services autonomously
- Track AI costs in real-time
- Work with physical payment terminals

## Links

- [x402 Protocol](https://www.x402.org/)
- [0xGasless](https://0xgasless.com/)
- [Avalanche Docs](https://docs.avax.network/)
- [Core Wallet](https://core.app/)

## License

**PROPRIETARY SOFTWARE**

Copyright © 2025 HeySalad Payments Ltd. All rights reserved.  
Author: Peter Machona

This software is proprietary and confidential. No license is granted for use, modification, or distribution without explicit written permission from HeySalad Payments Ltd.

See [LICENSE](./LICENSE) for full terms.

HeySalad Payments Ltd  
3rd Floor, 86-90 Paul Street, London, England, EC2A 4NE

---

## 📦 Repository Structure

This repository contains both hackathon projects:

```
x402/
├── sally-mobile/              # Sally Mobile App (React Native/Expo)
│   ├── app/(tabs)/
│   │   ├── tempo-wallet.tsx   # Tempo wallet screen
│   │   └── ...
│   ├── components/
│   │   ├── SpendingLimitsModal.tsx
│   │   └── ...
│   └── services/
│       └── autonomousShoppingService.ts
│
├── sally-api/                 # Sally API Backend (Cloudflare Workers)
│   ├── src/
│   │   ├── services/
│   │   │   ├── tempoPaymentService.ts  # ✅ Tempo integration
│   │   │   └── autonomousShoppingService.ts
│   │   └── routes/
│   │       ├── tempo.ts
│   │       └── shopping.ts
│   └── migrations/
│
├── x402-finance-agent/        # x402 Finance Agent (this folder)
│   ├── src/
│   │   ├── index.ts           # Main worker
│   │   ├── terminal.ts        # ESP32 terminal API
│   │   ├── chat.ts            # AI chat API
│   │   └── x402.ts            # x402 protocol
│   ├── migrations/
│   ├── README.md              # This file
│   └── TEMPO_HACKATHON_SUBMISSION.md
│
└── README.md                  # Root repository README
```

---

Built for Canteen x Tempo Hackathon 2026 & Hack2Build 2025 🚀
