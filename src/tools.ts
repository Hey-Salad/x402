/**
 * AI Agent Tools for x402 Payments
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

import type { Env, User, AIProvider } from './types';
import { 
  createTerminalPayment, 
  verifyPayment, 
  getUSDCBalance, 
  payForService 
} from './x402';
import { 
  createTransaction, 
  getUserTransactions, 
  getTokenPrice, 
  calculateCost,
  getUsageSummary,
  logAuditEvent 
} from './db';

interface ToolResult {
  success: boolean;
  data?: unknown;
  error?: string;
}

// ============ x402 Payment Tools ============

/**
 * Create an x402 payment request (for terminal or API)
 */
export async function createX402Payment(
  env: Env,
  user: User,
  args: { amount: number; description: string; terminal_id?: string }
): Promise<ToolResult> {
  try {
    if (args.amount < 0.01) {
      return { success: false, error: 'Minimum payment is $0.01 USDC' };
    }
    if (args.amount > 10000) {
      return { success: false, error: 'Maximum payment is $10,000 USDC' };
    }

    const payment = await createTerminalPayment(
      env,
      args.amount,
      args.description,
      args.terminal_id
    );

    // Store transaction record
    await createTransaction(env.DB, {
      user_id: user.id,
      type: 'x402_charge',
      amount: args.amount,
      currency: 'USDC',
      status: 'pending',
      description: args.description,
      metadata: JSON.stringify({
        payment_id: payment.payment_id,
        terminal_id: args.terminal_id,
        network: payment.network,
      }),
    });

    await logAuditEvent(env.DB, user.id, 'x402_payment_created', {
      payment_id: payment.payment_id,
      amount: args.amount,
      terminal_id: args.terminal_id,
    });

    return {
      success: true,
      data: {
        payment_id: payment.payment_id,
        qr_data: payment.qr_data,
        amount: args.amount,
        amount_units: payment.amount,
        asset: 'USDC',
        network: 'Avalanche C-Chain',
        expires_at: new Date(payment.expires_at).toISOString(),
        status: payment.status,
        message: `Scan QR code to pay $${args.amount.toFixed(2)} USDC on Avalanche`,
      },
    };
  } catch (error: any) {
    return { success: false, error: error.message };
  }
}

/**
 * Verify an x402 payment was completed
 */
export async function verifyX402Payment(
  env: Env,
  user: User,
  args: { payment_id: string }
): Promise<ToolResult> {
  try {
    const result = await verifyPayment(env, args.payment_id);

    if (result.success) {
      await logAuditEvent(env.DB, user.id, 'x402_payment_verified', {
        payment_id: args.payment_id,
        tx_hash: result.transactionHash,
      });
    }

    return {
      success: result.success,
      data: result.success
        ? {
            payment_id: args.payment_id,
            status: 'completed',
            transaction_hash: result.transactionHash,
            explorer_url: `https://snowtrace.io/tx/${result.transactionHash}`,
            message: 'Payment verified on Avalanche!',
          }
        : {
            payment_id: args.payment_id,
            status: 'pending',
            message: result.error || 'Payment not yet confirmed',
          },
    };
  } catch (error: any) {
    return { success: false, error: error.message };
  }
}

/**
 * Get wallet USDC balance
 */
export async function getWalletBalance(
  env: Env,
  args: { wallet_address: string }
): Promise<ToolResult> {
  try {
    if (!args.wallet_address.match(/^0x[a-fA-F0-9]{40}$/)) {
      return { success: false, error: 'Invalid wallet address' };
    }

    const balance = await getUSDCBalance(env, args.wallet_address);

    return {
      success: true,
      data: {
        wallet_address: args.wallet_address,
        balance: balance.balance,
        formatted: balance.formatted,
        asset: 'USDC',
        network: 'Avalanche C-Chain',
      },
    };
  } catch (error: any) {
    return { success: false, error: error.message };
  }
}

/**
 * Get transaction history
 */
export async function getTransactionHistory(
  env: Env,
  user: User,
  args: { limit?: number }
): Promise<ToolResult> {
  const transactions = await getUserTransactions(env.DB, user.id, args.limit || 10);

  return {
    success: true,
    data: {
      transactions: transactions.map((tx) => ({
        id: tx.id,
        type: tx.type,
        amount: tx.amount,
        currency: tx.currency,
        status: tx.status,
        tx_hash: tx.tx_hash,
        description: tx.description,
        date: tx.created_at,
      })),
      count: transactions.length,
    },
  };
}

// ============ AI Cost Tools ============

/**
 * Estimate AI operation cost
 */
export async function estimateAICost(
  env: Env,
  args: { provider: AIProvider; model: string; estimated_tokens: number }
): Promise<ToolResult> {
  try {
    const price = await getTokenPrice(env.DB, env.CACHE, args.provider, args.model);
    
    if (!price) {
      return { success: false, error: `No pricing found for ${args.provider}/${args.model}` };
    }

    // Assume 30% input, 70% output for typical generation
    const inputTokens = Math.floor(args.estimated_tokens * 0.3);
    const outputTokens = Math.floor(args.estimated_tokens * 0.7);
    const costs = calculateCost(price, inputTokens, outputTokens);

    return {
      success: true,
      data: {
        provider: args.provider,
        model: args.model,
        estimated_tokens: args.estimated_tokens,
        estimated_input_tokens: inputTokens,
        estimated_output_tokens: outputTokens,
        estimated_cost_usd: costs.totalCost,
        formatted: `~$${costs.totalCost.toFixed(4)} USD`,
        breakdown: {
          input_cost: costs.inputCost,
          output_cost: costs.outputCost,
        },
      },
    };
  } catch (error: any) {
    return { success: false, error: error.message };
  }
}

/**
 * Get AI usage report
 */
export async function getAIUsageReport(
  env: Env,
  user: User,
  args: { period: 'today' | 'week' | 'month' }
): Promise<ToolResult> {
  try {
    const summary = await getUsageSummary(env.DB, args.period, user.id);

    return {
      success: true,
      data: {
        period: args.period,
        total_requests: summary.total_requests,
        total_tokens: summary.total_tokens,
        total_cost_usd: summary.total_cost,
        formatted_cost: `$${summary.total_cost.toFixed(4)} USD`,
        avg_cost_per_request: summary.avg_cost_per_request,
        message: summary.total_requests > 0
          ? `You've made ${summary.total_requests} AI requests this ${args.period}, costing $${summary.total_cost.toFixed(4)}`
          : `No AI usage recorded for this ${args.period}`,
      },
    };
  } catch (error: any) {
    return { success: false, error: error.message };
  }
}

/**
 * Pay for an x402-enabled service
 */
export async function payForX402Service(
  env: Env,
  user: User,
  args: { service_url: string; max_amount: number }
): Promise<ToolResult> {
  try {
    if (args.max_amount < 0.001) {
      return { success: false, error: 'Minimum payment is $0.001 USDC' };
    }

    const result = await payForService(env, args.service_url, args.max_amount);

    if (result.success && result.cost && result.cost > 0) {
      // Log the payment
      await createTransaction(env.DB, {
        user_id: user.id,
        type: 'x402_payment',
        amount: result.cost,
        currency: 'USDC',
        status: 'completed',
        description: `x402 payment to ${args.service_url}`,
      });

      await logAuditEvent(env.DB, user.id, 'x402_service_payment', {
        service_url: args.service_url,
        cost: result.cost,
      });
    }

    return {
      success: result.success,
      data: result.success
        ? {
            service_url: args.service_url,
            cost: result.cost,
            response: result.data,
            message: result.cost && result.cost > 0
              ? `Paid $${result.cost.toFixed(4)} USDC for service access`
              : 'Service accessed (no payment required)',
          }
        : undefined,
      error: result.error,
    };
  } catch (error: any) {
    return { success: false, error: error.message };
  }
}

// ============ Tool Executor ============

export async function executeTool(
  env: Env,
  user: User,
  toolName: string,
  args: Record<string, unknown>
): Promise<ToolResult> {
  switch (toolName) {
    case 'create_x402_payment':
      return createX402Payment(env, user, args as { amount: number; description: string; terminal_id?: string });
    
    case 'verify_x402_payment':
      return verifyX402Payment(env, user, args as { payment_id: string });
    
    case 'get_wallet_balance':
      return getWalletBalance(env, args as { wallet_address: string });
    
    case 'get_transaction_history':
      return getTransactionHistory(env, user, args as { limit?: number });
    
    case 'estimate_ai_cost':
      return estimateAICost(env, args as { provider: AIProvider; model: string; estimated_tokens: number });
    
    case 'get_ai_usage_report':
      return getAIUsageReport(env, user, args as { period: 'today' | 'week' | 'month' });
    
    case 'pay_for_service':
      return payForX402Service(env, user, args as { service_url: string; max_amount: number });
    
    default:
      return { success: false, error: `Unknown tool: ${toolName}` };
  }
}
