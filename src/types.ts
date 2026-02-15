/**
 * Type Definitions for x402 Finance Agent
 * 
 * @copyright 2025 HeySalad Payments Ltd. All rights reserved.
 * @author Peter Machona
 * @license PROPRIETARY - See LICENSE file
 * 
 * CONFIDENTIAL AND PROPRIETARY
 * Unauthorized copying, modification, distribution, or use is strictly prohibited.
 * 
 * HeySalad Payments Ltd
 * 3rd Floor, 86-90 Paul Street, London, England, EC2A 4NE
 */

// Environment bindings
export interface Env {
  DB: D1Database;
  CACHE: KVNamespace;
  ENVIRONMENT: string;
  // x402 / Avalanche
  CHAIN_ID: string;
  CHAIN_NAME: string;
  X402_FACILITATOR_URL: string;
  USDC_CONTRACT: string;
  HEYSALAD_WALLET: string;
  PRIVATE_KEY: string;
  // AI
  OPENAI_API_KEY: string;
  DEEPSEEK_API_KEY?: string;
  // Admin
  ADMIN_API_KEY?: string;
}

// x402 Protocol Types
export interface X402PaymentRequest {
  maxAmountRequired: string;
  resource: string;
  description?: string;
  payTo: string;
  asset: string;
  network: string;
}

export interface X402PaymentPayload {
  signature: string;
  payload: {
    amount: string;
    asset: string;
    payTo: string;
    nonce: string;
    expiry: number;
  };
}

export interface X402SettlementResponse {
  success: boolean;
  transactionHash?: string;
  error?: string;
}

// AI Types
export type AIProvider = 'openai' | 'anthropic' | 'cloudflare' | 'elevenlabs' | 'google' | 'deepseek';

export interface Message {
  role: 'system' | 'user' | 'assistant' | 'tool';
  content: string;
  tool_call_id?: string;
  tool_calls?: ToolCall[];
}

export interface ToolCall {
  id: string;
  type: 'function';
  function: { name: string; arguments: string };
}

// Database Types
export interface User {
  id: string;
  wallet_address?: string;
  phone?: string;
  email?: string;
  name?: string;
  verified: boolean;
  created_at: string;
}

export interface Transaction {
  id: string;
  user_id: string;
  type: 'payment' | 'refund' | 'transfer' | 'x402_payment' | 'x402_charge';
  amount: number;
  currency: string;
  status: string;
  tx_hash?: string;
  description?: string;
  metadata?: string;
  created_at: string;
}

export interface Conversation {
  id: string;
  user_id: string;
  channel: string;
  messages: Message[];
  status: 'active' | 'closed';
  created_at: string;
  updated_at: string;
}

// Metering Types
export interface TokenPrice {
  id: string;
  provider: AIProvider;
  model: string;
  input_price_per_million: number;
  output_price_per_million: number;
  cached_input_price_per_million?: number;
  effective_date: string;
}

export interface UsageLog {
  id: string;
  request_id: string;
  user_id?: string;
  agent: string;
  provider: AIProvider;
  model: string;
  input_tokens: number;
  output_tokens: number;
  cached_tokens: number;
  input_cost: number;
  output_cost: number;
  total_cost: number;
  latency_ms?: number;
  success: boolean;
  error_message?: string;
  metadata?: Record<string, unknown>;
  created_at: string;
}

// Terminal Payment Types
export interface TerminalPaymentRequest {
  amount: number;
  currency: string;
  description: string;
  terminal_id: string;
  merchant_id?: string;
}

export interface TerminalPaymentResponse {
  payment_id: string;
  qr_data: string;
  amount: string;
  asset: string;
  network: string;
  expires_at: number;
  status: 'pending' | 'completed' | 'expired' | 'failed';
}

// Tool definitions
export const X402_FINANCE_TOOLS = [
  {
    type: 'function' as const,
    function: {
      name: 'create_x402_payment',
      description: 'Create an x402 payment request for the ESP32 terminal or API. Returns QR code data for payment.',
      parameters: {
        type: 'object',
        properties: {
          amount: { type: 'number', description: 'Amount in USD (USDC)' },
          description: { type: 'string', description: 'What the payment is for' },
          terminal_id: { type: 'string', description: 'Terminal device ID (optional)' },
        },
        required: ['amount', 'description'],
      },
    },
  },
  {
    type: 'function' as const,
    function: {
      name: 'verify_x402_payment',
      description: 'Verify an x402 payment was completed on-chain',
      parameters: {
        type: 'object',
        properties: {
          payment_id: { type: 'string', description: 'Payment ID to verify' },
        },
        required: ['payment_id'],
      },
    },
  },
  {
    type: 'function' as const,
    function: {
      name: 'get_wallet_balance',
      description: 'Get USDC balance for a wallet address on Avalanche',
      parameters: {
        type: 'object',
        properties: {
          wallet_address: { type: 'string', description: 'Wallet address to check' },
        },
        required: ['wallet_address'],
      },
    },
  },
  {
    type: 'function' as const,
    function: {
      name: 'get_transaction_history',
      description: 'Get recent x402 transactions for a user',
      parameters: {
        type: 'object',
        properties: {
          limit: { type: 'number', description: 'Number of transactions to return (default 10)' },
        },
      },
    },
  },
  {
    type: 'function' as const,
    function: {
      name: 'estimate_ai_cost',
      description: 'Estimate the cost of an AI operation before executing',
      parameters: {
        type: 'object',
        properties: {
          provider: { type: 'string', enum: ['openai', 'anthropic', 'cloudflare'] },
          model: { type: 'string', description: 'Model name (e.g., gpt-4o)' },
          estimated_tokens: { type: 'number', description: 'Estimated total tokens' },
        },
        required: ['provider', 'model', 'estimated_tokens'],
      },
    },
  },
  {
    type: 'function' as const,
    function: {
      name: 'get_ai_usage_report',
      description: 'Get AI usage and cost report',
      parameters: {
        type: 'object',
        properties: {
          period: { type: 'string', enum: ['today', 'week', 'month'], description: 'Time period' },
        },
        required: ['period'],
      },
    },
  },
  {
    type: 'function' as const,
    function: {
      name: 'pay_for_service',
      description: 'Make an x402 payment to access a paid service/API',
      parameters: {
        type: 'object',
        properties: {
          service_url: { type: 'string', description: 'URL of the x402-enabled service' },
          max_amount: { type: 'number', description: 'Maximum amount willing to pay in USDC' },
        },
        required: ['service_url', 'max_amount'],
      },
    },
  },
];
