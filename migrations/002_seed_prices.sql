-- HeySalad x402 Finance Agent - AI Token Prices Seed Data
-- 
-- Copyright (c) 2025 HEYSALAD PAYMENTS LTD
-- Author: Peter Machona
-- 
-- This software is licensed under the HeySalad Non-Commercial Open Source License.
-- See LICENSE file for details. Commercial use requires a separate license.
-- 
-- HeySalad® is a registered trademark of SALADHR TECHNOLOGY LTD (UK00004063403)
--
-- Seed AI Token Prices (November 2024)

INSERT OR REPLACE INTO token_prices (id, provider, model, input_price_per_million, output_price_per_million, cached_input_price_per_million, effective_date) VALUES
-- OpenAI
('openai-gpt-4o', 'openai', 'gpt-4o', 2.50, 10.00, 1.25, '2024-11-01'),
('openai-gpt-4o-mini', 'openai', 'gpt-4o-mini', 0.15, 0.60, 0.075, '2024-11-01'),
('openai-gpt-4-turbo', 'openai', 'gpt-4-turbo', 10.00, 30.00, NULL, '2024-11-01'),
('openai-gpt-4', 'openai', 'gpt-4', 30.00, 60.00, NULL, '2024-11-01'),
('openai-gpt-3.5-turbo', 'openai', 'gpt-3.5-turbo', 0.50, 1.50, NULL, '2024-11-01'),
('openai-o1', 'openai', 'o1', 15.00, 60.00, 7.50, '2024-11-01'),
('openai-o1-mini', 'openai', 'o1-mini', 3.00, 12.00, 1.50, '2024-11-01'),

-- Anthropic
('anthropic-claude-3-5-sonnet', 'anthropic', 'claude-3-5-sonnet-20241022', 3.00, 15.00, 0.30, '2024-11-01'),
('anthropic-claude-3-opus', 'anthropic', 'claude-3-opus-20240229', 15.00, 75.00, 1.50, '2024-11-01'),
('anthropic-claude-3-haiku', 'anthropic', 'claude-3-haiku-20240307', 0.25, 1.25, 0.03, '2024-11-01'),

-- Cloudflare (free tier)
('cloudflare-llama-3-1-8b', 'cloudflare', 'llama-3.1-8b-instruct', 0.00, 0.00, NULL, '2024-11-01'),
('cloudflare-bge-large', 'cloudflare', 'bge-large-en-v1.5', 0.00, 0.00, NULL, '2024-11-01'),

-- Google
('google-gemini-pro', 'google', 'gemini-pro', 0.50, 1.50, NULL, '2024-11-01'),
('google-gemini-flash', 'google', 'gemini-1.5-flash', 0.075, 0.30, NULL, '2024-11-01');
