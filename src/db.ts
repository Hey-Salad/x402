/**
 * Database Operations and AI Metering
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

import type { Message, User, Transaction, Conversation, UsageLog, TokenPrice, AIProvider } from './types';

// ============ User Operations ============

export async function getOrCreateUser(
  db: D1Database,
  identifier: { wallet_address?: string; phone?: string; email?: string }
): Promise<User> {
  let user: User | null = null;

  if (identifier.wallet_address) {
    user = await db.prepare('SELECT * FROM users WHERE wallet_address = ?').bind(identifier.wallet_address).first();
  } else if (identifier.phone) {
    user = await db.prepare('SELECT * FROM users WHERE phone = ?').bind(identifier.phone).first();
  } else if (identifier.email) {
    user = await db.prepare('SELECT * FROM users WHERE email = ?').bind(identifier.email).first();
  }

  if (user) return user;

  const id = crypto.randomUUID();
  const now = new Date().toISOString();

  await db
    .prepare('INSERT INTO users (id, wallet_address, phone, email, verified, created_at) VALUES (?, ?, ?, ?, ?, ?)')
    .bind(id, identifier.wallet_address || null, identifier.phone || null, identifier.email || null, 0, now)
    .run();

  return { id, ...identifier, verified: false, created_at: now } as User;
}

export async function getUserByWallet(db: D1Database, walletAddress: string): Promise<User | null> {
  return db.prepare('SELECT * FROM users WHERE wallet_address = ?').bind(walletAddress).first();
}

// ============ Conversation Operations ============

export async function getOrCreateConversation(
  db: D1Database,
  userId: string,
  channel: string
): Promise<Conversation> {
  const existing = await db
    .prepare('SELECT * FROM conversations WHERE user_id = ? AND status = ? ORDER BY updated_at DESC LIMIT 1')
    .bind(userId, 'active')
    .first<{ id: string; messages: string; user_id: string; channel: string; status: string; created_at: string; updated_at: string }>();

  if (existing) {
    return { ...existing, messages: JSON.parse(existing.messages || '[]') } as Conversation;
  }

  const id = crypto.randomUUID();
  const now = new Date().toISOString();

  await db
    .prepare('INSERT INTO conversations (id, user_id, channel, messages, status, created_at, updated_at) VALUES (?, ?, ?, ?, ?, ?, ?)')
    .bind(id, userId, channel, '[]', 'active', now, now)
    .run();

  return { id, user_id: userId, channel, messages: [], status: 'active', created_at: now, updated_at: now };
}

export async function updateConversation(db: D1Database, id: string, messages: Message[]): Promise<void> {
  await db
    .prepare('UPDATE conversations SET messages = ?, updated_at = ? WHERE id = ?')
    .bind(JSON.stringify(messages), new Date().toISOString(), id)
    .run();
}

// ============ Transaction Operations ============

export async function createTransaction(
  db: D1Database,
  data: Omit<Transaction, 'id' | 'created_at'>
): Promise<Transaction> {
  const id = crypto.randomUUID();
  const now = new Date().toISOString();

  await db
    .prepare(`
      INSERT INTO transactions (id, user_id, type, amount, currency, status, tx_hash, description, metadata, created_at) 
      VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
    `)
    .bind(
      id, 
      data.user_id, 
      data.type, 
      data.amount, 
      data.currency, 
      data.status, 
      data.tx_hash || null, 
      data.description || null,
      data.metadata || null,
      now
    )
    .run();

  return { id, ...data, created_at: now };
}

export async function getTransaction(db: D1Database, id: string): Promise<Transaction | null> {
  return db.prepare('SELECT * FROM transactions WHERE id = ?').bind(id).first();
}

export async function getUserTransactions(db: D1Database, userId: string, limit = 10): Promise<Transaction[]> {
  const result = await db
    .prepare('SELECT * FROM transactions WHERE user_id = ? ORDER BY created_at DESC LIMIT ?')
    .bind(userId, limit)
    .all<Transaction>();
  return result.results;
}

export async function updateTransactionStatus(
  db: D1Database, 
  id: string, 
  status: string, 
  txHash?: string
): Promise<void> {
  if (txHash) {
    await db.prepare('UPDATE transactions SET status = ?, tx_hash = ? WHERE id = ?').bind(status, txHash, id).run();
  } else {
    await db.prepare('UPDATE transactions SET status = ? WHERE id = ?').bind(status, id).run();
  }
}

// ============ Metering Operations ============

export async function getTokenPrice(
  db: D1Database,
  cache: KVNamespace,
  provider: AIProvider,
  model: string
): Promise<TokenPrice | null> {
  // Check KV cache first
  const cacheKey = `price:${provider}:${model}`;
  const cached = await cache.get(cacheKey, 'json');
  if (cached) return cached as TokenPrice;

  // Query DB
  const result = await db.prepare(`
    SELECT * FROM token_prices 
    WHERE provider = ? AND model = ?
    ORDER BY effective_date DESC
    LIMIT 1
  `).bind(provider, model).first();

  if (result) {
    const price = result as unknown as TokenPrice;
    await cache.put(cacheKey, JSON.stringify(price), { expirationTtl: 3600 });
    return price;
  }

  // Try fuzzy match
  const fuzzyResult = await db.prepare(`
    SELECT * FROM token_prices 
    WHERE provider = ? AND model LIKE ?
    ORDER BY effective_date DESC
    LIMIT 1
  `).bind(provider, `%${model}%`).first();

  if (fuzzyResult) {
    return fuzzyResult as unknown as TokenPrice;
  }

  return null;
}

export function calculateCost(
  price: TokenPrice,
  inputTokens: number,
  outputTokens: number,
  cachedTokens: number = 0
): { inputCost: number; outputCost: number; totalCost: number } {
  const inputCost = ((inputTokens - cachedTokens) * price.input_price_per_million) / 1_000_000;
  const cachedCost = price.cached_input_price_per_million
    ? (cachedTokens * price.cached_input_price_per_million) / 1_000_000
    : 0;
  const outputCost = (outputTokens * price.output_price_per_million) / 1_000_000;

  return {
    inputCost: inputCost + cachedCost,
    outputCost,
    totalCost: inputCost + cachedCost + outputCost,
  };
}

export async function logAIUsage(
  db: D1Database,
  cache: KVNamespace,
  params: {
    provider: AIProvider;
    model: string;
    input_tokens: number;
    output_tokens: number;
    cached_tokens?: number;
    user_id?: string;
    agent: string;
    request_id?: string;
    latency_ms?: number;
    success?: boolean;
    error_message?: string;
    metadata?: Record<string, unknown>;
  }
): Promise<UsageLog> {
  const {
    provider,
    model,
    input_tokens,
    output_tokens,
    cached_tokens = 0,
    user_id,
    agent,
    request_id = crypto.randomUUID(),
    latency_ms,
    success = true,
    error_message,
    metadata,
  } = params;

  // Get pricing
  const price = await getTokenPrice(db, cache, provider, model);
  let inputCost = 0;
  let outputCost = 0;
  let totalCost = 0;

  if (price) {
    const costs = calculateCost(price, input_tokens, output_tokens, cached_tokens);
    inputCost = costs.inputCost;
    outputCost = costs.outputCost;
    totalCost = costs.totalCost;
  }

  const id = crypto.randomUUID();
  const now = new Date().toISOString();

  await db.prepare(`
    INSERT INTO usage_logs (
      id, request_id, user_id, agent, provider, model,
      input_tokens, output_tokens, cached_tokens,
      input_cost, output_cost, total_cost,
      latency_ms, success, error_message, metadata, created_at
    ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
  `).bind(
    id,
    request_id,
    user_id || null,
    agent,
    provider,
    model,
    input_tokens,
    output_tokens,
    cached_tokens,
    inputCost,
    outputCost,
    totalCost,
    latency_ms || null,
    success ? 1 : 0,
    error_message || null,
    metadata ? JSON.stringify(metadata) : null,
    now
  ).run();

  // Update daily aggregate
  const date = now.split('T')[0];
  await updateDailyAggregate(db, {
    date,
    user_id,
    agent,
    provider,
    model,
    input_tokens,
    output_tokens,
    total_cost: totalCost,
    latency_ms,
    success,
  });

  return {
    id,
    request_id,
    user_id,
    agent,
    provider,
    model,
    input_tokens,
    output_tokens,
    cached_tokens,
    input_cost: inputCost,
    output_cost: outputCost,
    total_cost: totalCost,
    latency_ms,
    success,
    error_message,
    metadata,
    created_at: now,
  };
}

async function updateDailyAggregate(
  db: D1Database,
  params: {
    date: string;
    user_id?: string;
    agent: string;
    provider: AIProvider;
    model: string;
    input_tokens: number;
    output_tokens: number;
    total_cost: number;
    latency_ms?: number;
    success: boolean;
  }
): Promise<void> {
  const { date, user_id, agent, provider, model, input_tokens, output_tokens, total_cost, latency_ms, success } = params;

  const result = await db.prepare(`
    UPDATE daily_usage SET
      total_requests = total_requests + 1,
      total_input_tokens = total_input_tokens + ?,
      total_output_tokens = total_output_tokens + ?,
      total_cost = total_cost + ?,
      error_count = error_count + ?,
      updated_at = datetime('now')
    WHERE date = ? AND COALESCE(user_id, '') = COALESCE(?, '') AND agent = ? AND provider = ? AND model = ?
  `).bind(
    input_tokens,
    output_tokens,
    total_cost,
    success ? 0 : 1,
    date,
    user_id || '',
    agent,
    provider,
    model
  ).run();

  if (result.meta.changes === 0) {
    const id = crypto.randomUUID();
    await db.prepare(`
      INSERT INTO daily_usage (
        id, date, user_id, agent, provider, model,
        total_requests, total_input_tokens, total_output_tokens,
        total_cost, avg_latency_ms, error_count
      ) VALUES (?, ?, ?, ?, ?, ?, 1, ?, ?, ?, ?, ?)
    `).bind(
      id,
      date,
      user_id || null,
      agent,
      provider,
      model,
      input_tokens,
      output_tokens,
      total_cost,
      latency_ms || null,
      success ? 0 : 1
    ).run();
  }
}

export async function getUsageSummary(
  db: D1Database,
  period: 'today' | 'week' | 'month',
  userId?: string
): Promise<{
  period: string;
  total_requests: number;
  total_tokens: number;
  total_cost: number;
  avg_cost_per_request: number;
}> {
  const now = new Date();
  let startDate: string;

  switch (period) {
    case 'today':
      startDate = now.toISOString().split('T')[0];
      break;
    case 'week':
      const weekAgo = new Date(now.getTime() - 7 * 24 * 60 * 60 * 1000);
      startDate = weekAgo.toISOString().split('T')[0];
      break;
    case 'month':
      const monthAgo = new Date(now.getTime() - 30 * 24 * 60 * 60 * 1000);
      startDate = monthAgo.toISOString().split('T')[0];
      break;
  }

  const endDate = now.toISOString().split('T')[0];
  const userFilter = userId ? 'AND user_id = ?' : '';
  const bindings = userId ? [startDate, endDate, userId] : [startDate, endDate];

  const totals = await db.prepare(`
    SELECT 
      SUM(total_requests) as total_requests,
      SUM(total_input_tokens + total_output_tokens) as total_tokens,
      SUM(total_cost) as total_cost
    FROM daily_usage
    WHERE date >= ? AND date <= ? ${userFilter}
  `).bind(...bindings).first();

  const totalRequests = (totals?.total_requests as number) || 0;
  const totalCost = (totals?.total_cost as number) || 0;

  return {
    period,
    total_requests: totalRequests,
    total_tokens: (totals?.total_tokens as number) || 0,
    total_cost: totalCost,
    avg_cost_per_request: totalRequests > 0 ? totalCost / totalRequests : 0,
  };
}

// ============ Audit Logging ============

export async function logAuditEvent(
  db: D1Database,
  userId: string,
  action: string,
  details: Record<string, unknown>
): Promise<void> {
  await db
    .prepare('INSERT INTO audit_log (id, user_id, action, details, created_at) VALUES (?, ?, ?, ?, ?)')
    .bind(crypto.randomUUID(), userId, action, JSON.stringify(details), new Date().toISOString())
    .run();
}
