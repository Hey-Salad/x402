-- HeySalad x402 Finance Agent - Additional AI Models
-- 
-- Copyright (c) 2025 HEYSALAD PAYMENTS LTD
-- Author: Peter Machona
-- 
-- This software is licensed under the HeySalad Non-Commercial Open Source License.
-- See LICENSE file for details. Commercial use requires a separate license.
-- 
-- HeySalad® is a registered trademark of SALADHR TECHNOLOGY LTD (UK00004063403)
--
-- Add DeepSeek and GPT-5 series models (November 2025)

-- DeepSeek Models (Anthropic API compatible)
-- Base URL: https://api.deepseek.com/anthropic
INSERT OR REPLACE INTO token_prices (id, provider, model, input_price_per_million, output_price_per_million, cached_input_price_per_million, effective_date) VALUES
('deepseek-chat', 'deepseek', 'deepseek-chat', 0.14, 0.28, 0.014, '2025-11-01'),
('deepseek-coder', 'deepseek', 'deepseek-coder', 0.14, 0.28, 0.014, '2025-11-01'),
('deepseek-reasoner', 'deepseek', 'deepseek-reasoner', 0.55, 2.19, 0.14, '2025-11-01'),

-- OpenAI GPT-5 Series (estimated pricing based on trends)
('openai-gpt-5', 'openai', 'gpt-5', 5.00, 15.00, 2.50, '2025-11-01'),
('openai-gpt-5.1', 'openai', 'gpt-5.1', 7.50, 22.50, 3.75, '2025-11-01'),
('openai-gpt-5-codex', 'openai', 'gpt-5-codex', 10.00, 30.00, 5.00, '2025-11-01'),
('openai-gpt-codex-mini', 'openai', 'gpt-codex-mini', 1.00, 3.00, 0.50, '2025-11-01'),

-- Google Gemini 2.0 Series
('google-gemini-2-flash', 'google', 'gemini-2.0-flash', 0.10, 0.40, 0.025, '2025-11-01'),
('google-gemini-2-pro', 'google', 'gemini-2.0-pro', 1.25, 5.00, 0.315, '2025-11-01'),

-- Anthropic Claude 4 Series
('anthropic-claude-4-sonnet', 'anthropic', 'claude-4-sonnet', 4.00, 20.00, 0.40, '2025-11-01'),
('anthropic-claude-4-opus', 'anthropic', 'claude-4-opus', 20.00, 80.00, 2.00, '2025-11-01');
