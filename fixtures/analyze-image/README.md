# Analyze Image golden fixtures

Reference: ShareX Canary (`crates/sharex-tools/src/analyze_image.rs`).

Verified vectors in `binaries/analyze-image/analyze_image_tests.blood`:
- OpenAI Responses API (`/v1/responses`, `gpt-5.x` `minimal`->`none`, `store: false`, `reasoning.effort`, `text.verbosity`)
- OpenAI Legacy (`/v1/chat/completions`), Gemini (`generateContent`, `inline_data`), OpenRouter (`max_tokens: 1024`)
- Response parsers for all 4 providers (including error handling and null content)
- Model list sorting (case-insensitive), `connection_failure` truncation, `crlf` line endings
- `--job` `ConfigStatus`, `LoadModels`, and `Analyze` against HTTP stub without leaking API keys
