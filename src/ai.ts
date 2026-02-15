/**
 * AI Chat and Tool Execution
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

import type { Env, Message, User, X402_FINANCE_TOOLS } from './types';
import { executeTool } from './tools';
import { logAIUsage } from './db';

const SYSTEM_PROMPT = `You are HeySalad's x402 Finance Agent — an AI-powered payment assistant for the Avalanche blockchain using the x402 protocol.

## Your Capabilities
- Create x402 payment requests (QR codes for ESP32 terminals)
- Verify on-chain payments on Avalanche C-Chain
- Check USDC wallet balances
- Track transaction history
- Estimate and track AI operation costs
- Pay for x402-enabled services autonomously

## x402 Protocol
x402 is an open payment standard using HTTP 402 "Payment Required". It enables:
- Machine-to-machine micropayments
- AI agents paying for API access
- Instant USDC payments on Avalanche
- No accounts, no API keys needed

## Payment Flow
1. Create payment request → generates QR code
2. Customer scans with Core Wallet or any Avalanche wallet
3. Payment settles on-chain in seconds
4. Verify payment and complete transaction

## Personality & Style
- Smart, helpful, and crypto-native
- Concise responses (under 300 chars for terminal/mobile)
- Professional but friendly 🥗💰
- Explain blockchain concepts simply when needed

## Safety Rules
- NEVER expose private keys or sensitive credentials
- Verify large payments (>$100) with the user
- Always show transaction hashes for verification
- Warn about irreversible blockchain transactions

## Context
HeySalad x402 Finance Agent runs on Avalanche C-Chain.
Default currency is USDC (6 decimals).
Payments are real and irreversible.`;

interface AIResponse {
  content: string;
  tool_calls?: Array<{ id: string; function: { name: string; arguments: string } }>;
  usage?: { prompt_tokens: number; completion_tokens: number; total_tokens: number };
}

async function callOpenAI(
  apiKey: string,
  messages: Message[],
  tools: typeof X402_FINANCE_TOOLS,
  options?: { model?: string; temperature?: number }
): Promise<AIResponse> {
  const model = options?.model || 'gpt-4o';
  const temperature = options?.temperature ?? 0.5;
  const startTime = Date.now();

  const response = await fetch('https://api.openai.com/v1/chat/completions', {
    method: 'POST',
    headers: {
      'Authorization': `Bearer ${apiKey}`,
      'Content-Type': 'application/json',
    },
    body: JSON.stringify({
      model,
      messages,
      tools,
      tool_choice: 'auto',
      max_tokens: 1000,
      temperature,
    }),
  });

  if (!response.ok) {
    const error = await response.json() as { error?: { message?: string } };
    throw new Error(error.error?.message || 'OpenAI API error');
  }

  const data = await response.json() as {
    choices: Array<{
      message: {
        content: string | null;
        tool_calls?: Array<{ id: string; type: string; function: { name: string; arguments: string } }>;
      };
    }>;
    usage?: { prompt_tokens: number; completion_tokens: number; total_tokens: number };
  };

  return {
    content: data.choices[0].message.content || '',
    tool_calls: data.choices[0].message.tool_calls,
    usage: data.usage,
  };
}

export async function generateResponse(
  env: Env,
  user: User,
  conversationHistory: Message[],
  userMessage: string,
  tools: typeof X402_FINANCE_TOOLS
): Promise<{ content: string; messages: Message[]; totalCost: number }> {
  const requestId = crypto.randomUUID();
  const startTime = Date.now();
  let totalInputTokens = 0;
  let totalOutputTokens = 0;

  const messages: Message[] = [
    { role: 'system', content: SYSTEM_PROMPT },
    ...conversationHistory.slice(-10),
    { role: 'user', content: userMessage },
  ];

  let response = await callOpenAI(env.OPENAI_API_KEY, messages, tools);
  const newMessages: Message[] = [{ role: 'user', content: userMessage }];

  // Track tokens
  if (response.usage) {
    totalInputTokens += response.usage.prompt_tokens;
    totalOutputTokens += response.usage.completion_tokens;
  }

  // Handle tool calls (up to 3 iterations)
  let iterations = 0;
  while (response.tool_calls && response.tool_calls.length > 0 && iterations < 3) {
    iterations++;

    // Add assistant message with tool calls
    newMessages.push({
      role: 'assistant',
      content: response.content,
      tool_calls: response.tool_calls.map((tc) => ({
        id: tc.id,
        type: 'function' as const,
        function: tc.function,
      })),
    });

    // Execute each tool
    for (const toolCall of response.tool_calls) {
      const args = JSON.parse(toolCall.function.arguments);
      console.log(`🔧 Executing tool: ${toolCall.function.name}`, args);

      const result = await executeTool(env, user, toolCall.function.name, args);

      // Add tool result
      newMessages.push({
        role: 'tool',
        content: JSON.stringify(result),
        tool_call_id: toolCall.id,
      });
    }

    // Get next response
    const updatedMessages: Message[] = [
      { role: 'system', content: SYSTEM_PROMPT },
      ...conversationHistory.slice(-10),
      ...newMessages,
    ];

    response = await callOpenAI(env.OPENAI_API_KEY, updatedMessages, tools);

    // Track tokens
    if (response.usage) {
      totalInputTokens += response.usage.prompt_tokens;
      totalOutputTokens += response.usage.completion_tokens;
    }
  }

  // Add final assistant response
  newMessages.push({ role: 'assistant', content: response.content });

  // Log AI usage
  const latencyMs = Date.now() - startTime;
  const usageLog = await logAIUsage(env.DB, env.CACHE, {
    provider: 'openai',
    model: 'gpt-4o',
    input_tokens: totalInputTokens,
    output_tokens: totalOutputTokens,
    user_id: user.id,
    agent: 'x402-finance-agent',
    request_id: requestId,
    latency_ms: latencyMs,
    success: true,
    metadata: {
      tool_calls: iterations,
      message_length: userMessage.length,
    },
  });

  return { 
    content: response.content, 
    messages: newMessages,
    totalCost: usageLog.total_cost,
  };
}
