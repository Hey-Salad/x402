/**
 * HeySalad x402 Finance Agent - x402 Protocol Implementation
 * 
 * Copyright (c) 2025 HEYSALAD PAYMENTS LTD
 * Author: Peter Machona
 * 
 * This software is licensed under the HeySalad Non-Commercial Open Source License.
 * See LICENSE file for details. Commercial use requires a separate license.
 * 
 * HeySalad® is a registered trademark of SALADHR TECHNOLOGY LTD (UK00004063403)
 */

import type { Env, X402PaymentRequest, X402PaymentPayload, X402SettlementResponse, TerminalPaymentResponse } from './types';

// x402 Payment Protocol Implementation for Avalanche

/**
 * Generate x402 Payment Required response
 * This is what the server returns when payment is needed
 */
export function generatePaymentRequired(
  env: Env,
  amount: string,
  resource: string,
  description?: string
): X402PaymentRequest {
  return {
    maxAmountRequired: amount,
    resource,
    description: description || `Payment required for ${resource}`,
    payTo: env.HEYSALAD_WALLET,
    asset: env.USDC_CONTRACT,
    network: `avalanche-${env.CHAIN_ID}`,
  };
}

/**
 * Create a terminal payment request with QR code data
 */
export async function createTerminalPayment(
  env: Env,
  amount: number,
  description: string,
  terminalId?: string
): Promise<TerminalPaymentResponse> {
  const paymentId = crypto.randomUUID();
  const expiresAt = Date.now() + 5 * 60 * 1000; // 5 minutes
  
  // Amount in USDC (6 decimals)
  const amountInUnits = (amount * 1_000_000).toString();
  
  // Create payment request data for QR code
  const paymentRequest: X402PaymentRequest = {
    maxAmountRequired: amountInUnits,
    resource: `/api/terminal/pay/${paymentId}`,
    description,
    payTo: env.HEYSALAD_WALLET,
    asset: env.USDC_CONTRACT,
    network: `avalanche-${env.CHAIN_ID}`,
  };
  
  // Store pending payment in KV
  await env.CACHE.put(
    `payment:${paymentId}`,
    JSON.stringify({
      ...paymentRequest,
      terminal_id: terminalId,
      amount,
      status: 'pending',
      created_at: Date.now(),
      expires_at: expiresAt,
    }),
    { expirationTtl: 600 } // 10 minutes
  );
  
  // QR data is the payment request as base64 JSON
  const qrData = btoa(JSON.stringify({
    type: 'x402',
    version: '1.0',
    payment_id: paymentId,
    ...paymentRequest,
  }));
  
  return {
    payment_id: paymentId,
    qr_data: qrData,
    amount: amountInUnits,
    asset: env.USDC_CONTRACT,
    network: `avalanche-${env.CHAIN_ID}`,
    expires_at: expiresAt,
    status: 'pending',
  };
}

/**
 * Verify x402 payment via 0xGasless facilitator
 */
export async function verifyPayment(
  env: Env,
  paymentId: string,
  paymentHeader?: string
): Promise<X402SettlementResponse> {
  // Get stored payment request
  const stored = await env.CACHE.get(`payment:${paymentId}`, 'json') as any;
  if (!stored) {
    return { success: false, error: 'Payment not found or expired' };
  }
  
  if (stored.status === 'completed') {
    return { success: true, transactionHash: stored.tx_hash };
  }
  
  if (!paymentHeader) {
    return { success: false, error: 'X-PAYMENT header required' };
  }
  
  try {
    // Decode payment payload from header
    const paymentPayload: X402PaymentPayload = JSON.parse(atob(paymentHeader));
    
    // Verify with 0xGasless x402 facilitator
    const response = await fetch(`${env.X402_FACILITATOR_URL}/verify`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({
        payment: paymentPayload,
        expected: {
          amount: stored.maxAmountRequired,
          payTo: stored.payTo,
          asset: stored.asset,
          network: stored.network,
        },
      }),
    });
    
    if (!response.ok) {
      const error = await response.text();
      return { success: false, error: `Facilitator error: ${error}` };
    }
    
    const result = await response.json() as { verified: boolean; transactionHash?: string; error?: string };
    
    if (result.verified && result.transactionHash) {
      // Update payment status
      await env.CACHE.put(
        `payment:${paymentId}`,
        JSON.stringify({
          ...stored,
          status: 'completed',
          tx_hash: result.transactionHash,
          completed_at: Date.now(),
        }),
        { expirationTtl: 86400 } // Keep for 24 hours
      );
      
      return { success: true, transactionHash: result.transactionHash };
    }
    
    return { success: false, error: result.error || 'Payment verification failed' };
  } catch (error) {
    return { success: false, error: `Verification error: ${error}` };
  }
}

/**
 * Make an x402 payment to access a paid service
 * This is the client-side of x402 - paying for API access
 */
export async function payForService(
  env: Env,
  serviceUrl: string,
  maxAmount: number
): Promise<{ success: boolean; data?: any; error?: string; cost?: number }> {
  try {
    // First, make a request to get the 402 response
    const initialResponse = await fetch(serviceUrl, {
      method: 'GET',
      headers: { 'Accept': 'application/json' },
    });
    
    // If not 402, service doesn't require payment
    if (initialResponse.status !== 402) {
      if (initialResponse.ok) {
        const data = await initialResponse.json();
        return { success: true, data, cost: 0 };
      }
      return { success: false, error: `Service returned ${initialResponse.status}` };
    }
    
    // Parse 402 response
    const paymentRequired = await initialResponse.json() as X402PaymentRequest;
    const requiredAmount = parseFloat(paymentRequired.maxAmountRequired) / 1_000_000; // Convert from USDC units
    
    if (requiredAmount > maxAmount) {
      return { 
        success: false, 
        error: `Service requires $${requiredAmount} but max is $${maxAmount}` 
      };
    }
    
    // Create payment via 0xGasless facilitator
    const paymentResponse = await fetch(`${env.X402_FACILITATOR_URL}/pay`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({
        privateKey: env.PRIVATE_KEY, // Agent's wallet key
        payment: {
          amount: paymentRequired.maxAmountRequired,
          payTo: paymentRequired.payTo,
          asset: paymentRequired.asset,
          network: paymentRequired.network,
        },
      }),
    });
    
    if (!paymentResponse.ok) {
      const error = await paymentResponse.text();
      return { success: false, error: `Payment failed: ${error}` };
    }
    
    const paymentResult = await paymentResponse.json() as { 
      signature: string; 
      payload: string;
      transactionHash: string;
    };
    
    // Make the request again with X-PAYMENT header
    const paidResponse = await fetch(serviceUrl, {
      method: 'GET',
      headers: {
        'Accept': 'application/json',
        'X-PAYMENT': btoa(JSON.stringify({
          signature: paymentResult.signature,
          payload: paymentResult.payload,
        })),
      },
    });
    
    if (!paidResponse.ok) {
      return { success: false, error: `Service rejected payment: ${paidResponse.status}` };
    }
    
    const data = await paidResponse.json();
    return { success: true, data, cost: requiredAmount };
  } catch (error) {
    return { success: false, error: `Service error: ${error}` };
  }
}

/**
 * Get USDC balance for a wallet on Avalanche
 */
export async function getUSDCBalance(
  env: Env,
  walletAddress: string
): Promise<{ balance: number; formatted: string }> {
  // Use Avalanche C-Chain RPC
  const rpcUrl = 'https://api.avax.network/ext/bc/C/rpc';
  
  // ERC20 balanceOf call
  const data = `0x70a08231000000000000000000000000${walletAddress.slice(2).toLowerCase()}`;
  
  try {
    const response = await fetch(rpcUrl, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({
        jsonrpc: '2.0',
        id: 1,
        method: 'eth_call',
        params: [
          { to: env.USDC_CONTRACT, data },
          'latest',
        ],
      }),
    });
    
    const result = await response.json() as { result: string };
    const balanceHex = result.result;
    const balanceUnits = parseInt(balanceHex, 16);
    const balance = balanceUnits / 1_000_000; // USDC has 6 decimals
    
    return {
      balance,
      formatted: `$${balance.toFixed(2)} USDC`,
    };
  } catch (error) {
    console.error('Balance check error:', error);
    return { balance: 0, formatted: '$0.00 USDC' };
  }
}

/**
 * Generate x402 middleware response
 */
export function x402Response(paymentRequest: X402PaymentRequest): Response {
  return new Response(JSON.stringify(paymentRequest), {
    status: 402,
    headers: {
      'Content-Type': 'application/json',
      'X-Payment-Required': 'true',
      'Access-Control-Allow-Origin': '*',
      'Access-Control-Expose-Headers': 'X-Payment-Required',
    },
  });
}
