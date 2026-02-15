/**
 * HeySalad x402 Finance Agent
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

import type { Env, X402_FINANCE_TOOLS } from './types';
import { X402_FINANCE_TOOLS as tools } from './types';
import { getOrCreateUser, getOrCreateConversation, updateConversation } from './db';
import { generateResponse } from './ai';
import { 
  createTerminalPayment, 
  verifyPayment, 
  generatePaymentRequired, 
  x402Response,
  getUSDCBalance 
} from './x402';

const CORS_HEADERS = {
  'Access-Control-Allow-Origin': '*',
  'Access-Control-Allow-Methods': 'GET, POST, OPTIONS',
  'Access-Control-Allow-Headers': 'Content-Type, Authorization, X-Payment, X-API-Key',
  'Access-Control-Expose-Headers': 'X-Payment-Required, X-Payment-Response',
};

function json(data: unknown, status = 200): Response {
  return new Response(JSON.stringify(data), {
    status,
    headers: { 'Content-Type': 'application/json', ...CORS_HEADERS },
  });
}

// Rate limiting
async function checkRateLimit(cache: KVNamespace, key: string, limit: number, windowSec: number): Promise<boolean> {
  const current = await cache.get(`rl:${key}`);
  const count = current ? parseInt(current) : 0;
  if (count >= limit) return false;
  await cache.put(`rl:${key}`, String(count + 1), { expirationTtl: windowSec });
  return true;
}

// ============ Terminal API Endpoints ============

/**
 * POST /api/terminal/create-payment
 * Create a payment request for ESP32 terminal
 */
async function handleTerminalCreatePayment(request: Request, env: Env): Promise<Response> {
  const body = await request.json() as { 
    amount: number; 
    description: string; 
    terminal_id: string;
    merchant_id?: string;
  };

  if (!body.amount || !body.description || !body.terminal_id) {
    return json({ error: 'amount, description, and terminal_id required' }, 400);
  }

  if (body.amount < 0.01 || body.amount > 10000) {
    return json({ error: 'Amount must be between $0.01 and $10,000' }, 400);
  }

  try {
    const payment = await createTerminalPayment(
      env,
      body.amount,
      body.description,
      body.terminal_id
    );

    return json({
      success: true,
      data: payment,
    });
  } catch (error) {
    console.error('Terminal payment error:', error);
    return json({ error: 'Failed to create payment' }, 500);
  }
}

/**
 * GET /api/terminal/payment/:id
 * Check payment status (polled by ESP32)
 */
async function handleTerminalPaymentStatus(paymentId: string, env: Env): Promise<Response> {
  const stored = await env.CACHE.get(`payment:${paymentId}`, 'json') as any;
  
  if (!stored) {
    return json({ error: 'Payment not found or expired' }, 404);
  }

  return json({
    success: true,
    data: {
      payment_id: paymentId,
      status: stored.status,
      amount: stored.amount,
      tx_hash: stored.tx_hash,
      created_at: stored.created_at,
      expires_at: stored.expires_at,
    },
  });
}

/**
 * POST /api/terminal/verify/:id
 * Verify payment with X-PAYMENT header
 */
async function handleTerminalVerify(paymentId: string, request: Request, env: Env): Promise<Response> {
  const paymentHeader = request.headers.get('X-Payment');
  
  const result = await verifyPayment(env, paymentId, paymentHeader || undefined);

  if (result.success) {
    return json({
      success: true,
      data: {
        payment_id: paymentId,
        status: 'completed',
        transaction_hash: result.transactionHash,
      },
    }, 200);
  }

  return json({
    success: false,
    error: result.error,
    data: {
      payment_id: paymentId,
      status: 'pending',
    },
  }, 402);
}

// ============ x402 Protected Endpoint Example ============

/**
 * GET /api/premium/data
 * Example x402-protected endpoint
 */
async function handlePremiumData(request: Request, env: Env): Promise<Response> {
  const paymentHeader = request.headers.get('X-Payment');
  
  // If no payment header, return 402
  if (!paymentHeader) {
    const paymentRequest = generatePaymentRequired(
      env,
      '100000', // $0.10 USDC (6 decimals)
      '/api/premium/data',
      'Access to premium HeySalad data'
    );
    return x402Response(paymentRequest);
  }

  // Verify payment
  // In production, you'd verify the signature and check the facilitator
  try {
    const payload = JSON.parse(atob(paymentHeader));
    // Simplified verification - in production use facilitator
    
    return json({
      success: true,
      data: {
        message: 'Welcome to premium data!',
        timestamp: Date.now(),
        premium_content: {
          insight: 'AI agents are the future of payments',
          stats: { daily_transactions: 1234, total_volume: 56789 },
        },
      },
    });
  } catch (error) {
    return json({ error: 'Invalid payment' }, 400);
  }
}

// ============ Chat API ============

/**
 * POST /api/chat
 * AI chat endpoint
 */
async function handleChat(request: Request, env: Env): Promise<Response> {
  const body = await request.json() as { 
    message: string; 
    wallet_address?: string;
    session_id?: string;
  };

  if (!body.message) {
    return json({ error: 'message required' }, 400);
  }

  // Get or create user
  let user;
  if (body.wallet_address) {
    user = await getOrCreateUser(env.DB, { wallet_address: body.wallet_address });
  } else {
    // Anonymous user with session
    const sessionId = body.session_id || crypto.randomUUID();
    user = await getOrCreateUser(env.DB, { wallet_address: `session:${sessionId}` });
  }

  // Rate limit
  if (!(await checkRateLimit(env.CACHE, user.id, 20, 60))) {
    return json({ error: 'Rate limited. Please wait.' }, 429);
  }

  const conversation = await getOrCreateConversation(env.DB, user.id, 'api');

  try {
    const { content, messages, totalCost } = await generateResponse(
      env,
      user,
      conversation.messages,
      body.message,
      tools
    );

    await updateConversation(env.DB, conversation.id, [...conversation.messages, ...messages]);

    return json({
      success: true,
      data: {
        response: content,
        conversation_id: conversation.id,
        ai_cost_usd: totalCost,
      },
    });
  } catch (error) {
    console.error('Chat error:', error);
    return json({ error: 'Failed to process message' }, 500);
  }
}

// ============ Wallet API ============

/**
 * GET /api/wallet/:address/balance
 */
async function handleWalletBalance(address: string, env: Env): Promise<Response> {
  if (!address.match(/^0x[a-fA-F0-9]{40}$/)) {
    return json({ error: 'Invalid wallet address' }, 400);
  }

  const balance = await getUSDCBalance(env, address);

  return json({
    success: true,
    data: {
      address,
      balance: balance.balance,
      formatted: balance.formatted,
      asset: 'USDC',
      network: 'Avalanche C-Chain',
    },
  });
}

// ============ Health & Info ============

async function handleHealth(env: Env): Promise<Response> {
  let dbStatus = 'unknown';
  try {
    await env.DB.prepare('SELECT 1').first();
    dbStatus = 'healthy';
  } catch {
    dbStatus = 'error';
  }

  return json({
    status: 'ok',
    service: 'x402-finance-agent',
    version: '1.0.0',
    network: 'avalanche',
    chain_id: env.CHAIN_ID,
    database: dbStatus,
    timestamp: Date.now(),
  });
}

async function handleInfo(env: Env): Promise<Response> {
  return json({
    name: 'HeySalad x402 Finance Agent',
    version: '1.0.0',
    description: 'AI-powered payment agent using x402 protocol on Avalanche',
    network: {
      name: 'Avalanche C-Chain',
      chain_id: env.CHAIN_ID,
      asset: 'USDC',
      contract: env.USDC_CONTRACT,
    },
    endpoints: {
      chat: 'POST /api/chat',
      terminal: {
        create: 'POST /api/terminal/create-payment',
        status: 'GET /api/terminal/payment/:id',
        verify: 'POST /api/terminal/verify/:id',
      },
      wallet: 'GET /api/wallet/:address/balance',
      premium: 'GET /api/premium/data (x402 protected)',
    },
    x402: {
      facilitator: env.X402_FACILITATOR_URL,
      docs: 'https://docs.cdp.coinbase.com/x402',
    },
  });
}

// ============ WebSocket for Terminal ============

/**
 * WebSocket endpoint for real-time payment updates
 * ESP32 can connect here to get instant payment confirmations
 */
async function handleWebSocket(request: Request, env: Env): Promise<Response> {
  const upgradeHeader = request.headers.get('Upgrade');
  if (upgradeHeader !== 'websocket') {
    return json({ error: 'Expected WebSocket' }, 426);
  }

  // Note: Cloudflare Workers WebSocket requires Durable Objects
  // For hackathon, we'll use polling instead
  return json({ 
    error: 'WebSocket not implemented. Use polling on /api/terminal/payment/:id',
    polling_interval_ms: 2000,
  }, 501);
}

// ============ Main Router ============

export default {
  async fetch(request: Request, env: Env): Promise<Response> {
    if (request.method === 'OPTIONS') {
      return new Response(null, { headers: CORS_HEADERS });
    }

    const url = new URL(request.url);
    const path = url.pathname;

    try {
      // Health & Info
      if (path === '/health') return handleHealth(env);
      if (path === '/' || path === '/info') return handleInfo(env);

      // Terminal API
      if (path === '/api/terminal/create-payment' && request.method === 'POST') {
        return handleTerminalCreatePayment(request, env);
      }
      if (path.startsWith('/api/terminal/payment/') && request.method === 'GET') {
        const paymentId = path.split('/').pop()!;
        return handleTerminalPaymentStatus(paymentId, env);
      }
      if (path.startsWith('/api/terminal/verify/') && request.method === 'POST') {
        const paymentId = path.split('/').pop()!;
        return handleTerminalVerify(paymentId, request, env);
      }

      // Chat API
      if (path === '/api/chat' && request.method === 'POST') {
        return handleChat(request, env);
      }

      // Wallet API
      if (path.match(/^\/api\/wallet\/0x[a-fA-F0-9]{40}\/balance$/) && request.method === 'GET') {
        const address = path.split('/')[3];
        return handleWalletBalance(address, env);
      }

      // x402 Protected Example
      if (path === '/api/premium/data' && request.method === 'GET') {
        return handlePremiumData(request, env);
      }

      // WebSocket (for future)
      if (path === '/ws') {
        return handleWebSocket(request, env);
      }

      return json({ error: 'Not found' }, 404);
    } catch (error) {
      console.error('Unhandled error:', error);
      return json({ error: 'Internal server error' }, 500);
    }
  },
};
