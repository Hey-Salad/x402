# HeySalad® x402 Finance Agent ⚡

![HeySalad x402 Finance Agent](screenshots/sc.png)

> **AI-powered payment agent using the x402 protocol for machine-to-machine micropayments on Avalanche**

An autonomous payment system enabling AI agents to pay for services without human intervention, featuring physical ESP32 payment terminals and real-time AI cost tracking.

[![Cloudflare Workers](https://img.shields.io/badge/Cloudflare-Workers-orange.svg)](https://workers.cloudflare.com/)
[![TypeScript](https://img.shields.io/badge/TypeScript-5.0-blue.svg)](https://www.typescriptlang.org/)
[![Avalanche](https://img.shields.io/badge/Avalanche-C--Chain-red.svg)](https://www.avax.network/)
[![x402 Protocol](https://img.shields.io/badge/x402-Protocol-green.svg)](https://www.x402.org/)
[![License](https://img.shields.io/badge/License-Non--Commercial-orange.svg)](#license)

## 🏆 **Hack2Build Hackathon Entry**

**Submitted for AI-Powered Financial Agents (x402) Track**

This project demonstrates innovations in:
- HTTP 402 native machine-to-machine payments
- Autonomous AI agent payment capabilities
- Physical payment terminal integration
- Real-time AI operation cost metering

---

## ‼️ **Problem Statement**

### What problem are you addressing?

AI agents need to pay for services autonomously, but current payment systems require human intervention, API keys, subscriptions, and complex authentication. **There's no native way for machines to pay machines.**

### Who experiences this problem?

| Segment | Pain Point |
|---------|------------|
| **B2B Developers** | Building AI agents that need to access paid APIs |
| **B2B Companies** | Running autonomous AI workflows consuming external services |
| **B2C End Users** | Want AI assistants to handle payments on their behalf |

**Primary Persona:** AI/ML engineers building agentic systems that need to pay for data, compute, or API access without human-in-the-loop.

### How is it currently solved?

- Pre-funded API keys with rate limits
- Subscription models that don't scale with usage
- Manual payment approval workflows
- Credit card on file with monthly billing

**All require human setup and don't support true machine autonomy.**

---

## 💡 **Our Solution**

**x402 Finance Agent** enables:

| Feature | Description |
|---------|-------------|
| 🔗 **HTTP 402 Native Payments** | Services return "Payment Required" with details, agents pay instantly |
| ⛓️ **On-chain Settlement** | USDC on Avalanche for instant, verifiable payments |
| 📊 **AI Cost Transparency** | Every AI operation is metered and tracked |
| 📱 **Physical Terminals** | ESP32 devices for real-world x402 payments |
| 💨 **Gasless Transactions** | 0xGasless facilitator removes friction |

---

## ✨ **Key Features**

### 🤖 **AI Chat Interface**
- GPT-4o powered financial assistant
- Natural language payment creation
- Wallet balance inquiries
- Transaction history queries

### 💳 **x402 Payment Protocol**
- HTTP 402 "Payment Required" responses
- Automatic payment signing and verification
- On-chain USDC settlement (~2 seconds)
- Payment expiration handling

### 📱 **ESP32 Payment Terminal**
- Round 240x240 color display
- QR code generation for payments
- Real-time payment status polling
- Audio feedback for transactions
- BLE mobile app control

### 📊 **AI Metering System**
- Per-request token usage tracking
- Cost calculation by provider/model
- Daily usage aggregates
- Usage reports and analytics

---

## 📱 **Screenshots**

| Terminal Idle | QR Payment | Payment Success | Web Dashboard |
|---------------|------------|-----------------|---------------|
| ![Idle](screenshots/terminal_idle.png) | ![QR](screenshots/terminal_qr.png) | ![Success](screenshots/terminal_success.png) | ![Dashboard](screenshots/web_dashboard.png) |

| Chat Interface | x402 Flow | AI Metering | Setup Mode |
|----------------|-----------|-------------|------------|
| ![Chat](screenshots/chat_interface.png) | ![x402](screenshots/x402_flow.png) | ![Metering](screenshots/ai_metering.png) | ![Setup](screenshots/setup_mode.png) |

---

## 🏗️ **Architecture**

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
│  │  • Cost Calculation per request               │         │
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

### **Main Components**

| Component | Technology | Purpose |
|-----------|------------|---------|
| **x402 Finance Agent** | Cloudflare Worker | AI chat + payment APIs |
| **ESP32 Terminal** | Arduino/PlatformIO | Physical QR payment device |
| **0xGasless Facilitator** | External Service | Gasless USDC transfers |
| **Avalanche C-Chain** | Blockchain | Settlement layer |

---

## 🔄 **User Journeys**

### For AI Agent (Machine-to-Machine)

```mermaid
sequenceDiagram
    Agent->>API: GET /protected-resource
    API-->>Agent: 402 Payment Required (USDC amount)
    Agent->>0xGasless: Sign payment
    0xGasless-->>Agent: Payment signature
    Agent->>API: GET /protected-resource + X-Payment header
    API->>Avalanche: Verify on-chain
    Avalanche-->>API: Payment confirmed
    API-->>Agent: 200 OK + Resource data
```

### For Physical Terminal

```mermaid
sequenceDiagram
    Merchant->>Terminal: Press button
    Terminal->>API: Create payment request
    API-->>Terminal: Payment ID + QR data
    Terminal->>Display: Show QR code
    Customer->>Wallet: Scan QR with Core Wallet
    Wallet->>Avalanche: Send USDC
    Terminal->>API: Poll status (every 2s)
    API->>Avalanche: Check payment
    Avalanche-->>API: Confirmed
    API-->>Terminal: Status: completed
    Terminal->>Display: Success screen + sound
```

---

## 🛠️ **Technical Implementation**

### **Project Structure**

```
x402-finance-agent/
├── src/
│   ├── index.ts          # Main router & endpoints
│   ├── ai.ts             # GPT-4o integration
│   ├── db.ts             # D1 database operations
│   ├── tools.ts          # AI tool implementations
│   ├── types.ts          # TypeScript definitions
│   └── x402.ts           # x402 protocol implementation
├── migrations/
│   ├── 001_schema.sql    # Database schema
│   ├── 002_seed_prices.sql # AI model pricing
│   └── 003_add_new_models.sql
├── heysalad-x402-terminal/
│   ├── src/main.cpp      # ESP32 firmware
│   ├── include/config.h  # Terminal configuration
│   ├── data/index.html   # Web dashboard
│   └── platformio.ini    # Build configuration
├── wrangler.toml         # Cloudflare config
└── package.json
```

### **API Endpoints**

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/chat` | POST | AI chat with payment tools |
| `/api/terminal/create-payment` | POST | Create QR payment |
| `/api/terminal/payment/:id` | GET | Check payment status |
| `/api/terminal/verify/:id` | POST | Verify with X-Payment |
| `/api/wallet/:address/balance` | GET | Get USDC balance |
| `/api/premium/data` | GET | x402-protected endpoint |
| `/health` | GET | Service health check |

### **x402 Payment Flow**

```typescript
// 1. Service returns 402 when payment required
GET /api/premium/data
→ 402 Payment Required
{
  "maxAmountRequired": "100000",  // $0.10 USDC
  "payTo": "0x...",
  "asset": "0xB97EF9Ef8734C71904D8002F8b6Bc66Dd9c48a6E",
  "network": "avalanche-43114"
}

// 2. Client signs payment and retries
GET /api/premium/data
X-Payment: <base64 encoded signature>
→ 200 OK + data
```

---

## 🚀 **Getting Started**

### **Prerequisites**

- Node.js 18+ with npm
- Wrangler CLI (`npm install -g wrangler`)
- Cloudflare account
- OpenAI API key
- (Optional) ESP32-S3 + GC9A01A display for terminal

### **Installation**

```bash
# Clone repository
git clone https://github.com/Hey-Salad/x402-finance-agent.git
cd x402-finance-agent

# Install dependencies
npm install

# Login to Cloudflare
wrangler login
```

### **Database Setup**

```bash
# Create D1 database
npm run db:create
# Update wrangler.toml with the database_id

# Create KV namespace
npm run kv:create
# Update wrangler.toml with the KV id

# Run migrations
npm run db:migrate:local
npm run db:seed:local
```

### **Environment Setup**

Create `.dev.vars` for local development:

```env
OPENAI_API_KEY=your-openai-api-key
PRIVATE_KEY=your-wallet-private-key
ADMIN_API_KEY=your-admin-key
```

Set production secrets:

```bash
wrangler secret put OPENAI_API_KEY
wrangler secret put PRIVATE_KEY
wrangler secret put ADMIN_API_KEY
```

### **Run Locally**

```bash
npm run dev
# API available at http://localhost:8787
```

### **Deploy**

```bash
npm run deploy
```

---

## 📟 **ESP32 Terminal Setup**

See [heysalad-x402-terminal/README.md](heysalad-x402-terminal/README.md) for detailed hardware setup.

### **Quick Start**

```bash
cd heysalad-x402-terminal

# Build and upload firmware
pio run -t upload

# Upload web assets to SPIFFS
pio run -t uploadfs
```

### **Hardware Required**

| Part | Cost |
|------|------|
| XIAO ESP32-S3 Sense | ~$14 |
| GC9A01A Round Display 240x240 | ~$8 |
| Passive Buzzer (optional) | ~$0.50 |
| **Total** | **~$25** |

---

## 📋 **MoSCoW Prioritization**

### ✅ Must Have
- [x] x402 payment request generation (HTTP 402)
- [x] On-chain USDC verification on Avalanche
- [x] AI chat interface with payment tools
- [x] ESP32 terminal QR code display
- [x] Wallet balance checking
- [x] AI token metering and cost tracking

### 📌 Should Have
- [x] 0xGasless facilitator integration
- [x] Transaction history and reporting
- [x] WebSocket real-time updates
- [x] Multi-terminal support
- [x] Payment expiration handling

### 💭 Could Have
- [ ] Voice payments via ElevenLabs
- [ ] WhatsApp payment notifications
- [ ] Recurring x402 subscriptions
- [ ] Multi-currency support
- [ ] Payment analytics dashboard

### ❌ Won't Have (this hackathon)
- Fiat on/off ramp integration
- Multi-chain support (ETH, Base)
- Hardware wallet signing
- Merchant onboarding portal
- Compliance/KYC for large payments

---

## 🧪 **Testing**

### **API Testing**

```bash
# Health check
curl http://localhost:8787/health

# Create payment
curl -X POST http://localhost:8787/api/terminal/create-payment \
  -H "Content-Type: application/json" \
  -d '{"amount": 5.00, "description": "Coffee", "terminal_id": "test-001"}'

# Chat with AI
curl -X POST http://localhost:8787/api/chat \
  -H "Content-Type: application/json" \
  -d '{"message": "What is my wallet balance?", "wallet_address": "0x..."}'
```

### **x402 Flow Testing**

```bash
# First request - get 402
curl http://localhost:8787/api/premium/data
# Returns: 402 Payment Required

# Second request with payment (after signing)
curl http://localhost:8787/api/premium/data \
  -H "X-Payment: <base64-payment>"
# Returns: 200 OK + data
```

---

## 🔧 **Tech Stack**

| Layer | Technology |
|-------|------------|
| **Runtime** | Cloudflare Workers (Edge) |
| **Database** | Cloudflare D1 (SQLite) |
| **Cache** | Cloudflare KV |
| **AI** | OpenAI GPT-4o |
| **Blockchain** | Avalanche C-Chain |
| **x402** | 0xGasless Facilitator |
| **Hardware** | ESP32-S3 + GC9A01A |
| **Asset** | USDC (6 decimals) |

---

## 🤝 **Contributing**

We welcome contributions to improve this project:

1. **Fork** the repository
2. **Create** a feature branch (`git checkout -b feature/amazing-feature`)
3. **Commit** your changes (`git commit -m 'Add amazing feature'`)
4. **Push** to the branch (`git push origin feature/amazing-feature`)
5. **Open** a Pull Request

### **Development Guidelines**

- Follow existing TypeScript patterns
- Test on both local and deployed environments
- Update documentation for new features
- Maintain security best practices

---

## 📚 **Resources**

- **x402 Protocol:** [x402.org](https://www.x402.org/)
- **0xGasless:** [0xgasless.com](https://0xgasless.com/)
- **Avalanche Docs:** [docs.avax.network](https://docs.avax.network/)
- **Core Wallet:** [core.app](https://core.app/)
- **Cloudflare Workers:** [workers.cloudflare.com](https://workers.cloudflare.com/)

---

## 👥 **Team**

**Team Name:** HeySalad

### Why is our team uniquely positioned?

- ✅ Already built a comprehensive food-tech platform with multiple deployed agents
- ✅ Deep experience with Cloudflare Workers edge infrastructure
- ✅ Working ESP32 hardware integration for physical payment terminals
- ✅ Existing Stripe integration that can bridge fiat ↔ crypto
- ✅ Real-world use case: grocery shopping platform with AI agents that need to pay for services

---

## ⚖️ **License**

This project is licensed under the **HeySalad Non-Commercial Open Source License**.

### You CAN:
- ✅ Use for personal projects and learning
- ✅ Modify and create derivative works
- ✅ Share and distribute (with attribution)
- ✅ Use for academic/research purposes

### You CANNOT:
- ❌ Use for commercial purposes without a license
- ❌ Sell the software or derivatives
- ❌ Use HeySalad® trademarks without permission

### Commercial Licensing

For commercial use, contact **HEYSALAD PAYMENTS LTD**:
- 📧 Email: peter@heysalad.com
- 🌐 Website: https://heysalad.com

See the [LICENSE](LICENSE) file for full details.

---

**HEYSALAD PAYMENTS LTD**  
Registered office: 3rd Floor, 86-90 Paul Street, London, England, EC2A 4NE

**HeySalad®** (UK Trademark Registration No. **UK00004063403**) is a registered trademark of **SALADHR TECHNOLOGY LTD**.

---

## ⚠️ **Disclaimer**

This is an experimental prototype built for educational and hackathon purposes. The software is provided "as is" without warranties. Users should exercise caution and never use real cryptocurrency funds without proper testing and security audits.

**Not financial advice.** **Use at your own risk.** **Test with small amounts only.**

---

<div align="center">

**Built with ❤️ for the Hack2Build Hackathon**

*Enabling the future of autonomous AI payments*

[⭐ Star this repo](https://github.com/Hey-Salad/x402-finance-agent) • [🐛 Report Issues](https://github.com/Hey-Salad/x402-finance-agent/issues) • [💬 Discussions](https://github.com/Hey-Salad/x402-finance-agent/discussions)

</div>
