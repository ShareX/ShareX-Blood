# Analyze Image contract 1

`analyze-image` sends an image (file or captured screen region) with a prompt to an AI vision provider (**OpenAI Responses**, **OpenAI Legacy Chat Completions**, **Google Gemini**, or **OpenRouter**), matching ShareX Canary (`crates/sharex-tools/src/analyze_image.rs`).

## Transport & security notice

Uses Blood's own `pkg/http` and `pkg/tls` (TLS 1.3) via `pkg/upload`. Internal review complete; **not** an independent third-party audit. The Gemini key travels in the `x-goog-api-key` header, never in the address. API keys are removed from every error a provider sends back before it is shown, logged, or returned by `--job`. The window covers the key until **Show** is pressed or the key is edited.

Settings are written to a file only the user can read, by atomic replacement. Fields this version does not know are kept. A settings file that is not a valid JSON object is never overwritten: the save fails and says so.

PNG, JPEG, WebP and GIF files are recognized by their content and sent as they are. Other readable images are converted to PNG first. With an empty prompt every provider gets the default prompt.

## Modes

| Command | What it does |
| --- | --- |
| `analyze-image [FILE] [--region] [--personal-folder DIR]` | Opens the Blood Sheet window (optional file or immediate screen region pick). |
| `analyze-image analyze FILE [--prompt TEXT] [--provider openai\|gemini\|openrouter\|openai-legacy] [--json]` | Analyzes `FILE` and prints the answer text (or JSON). |
| `analyze-image models [--provider ...] [--json]` | Lists available models from the provider's `/v1/models` endpoint, sorted case-insensitively. |
| `analyze-image test-connection [--provider ...] [--json]` | Tests the provider connection using the models endpoint. |
| `analyze-image --job` | Reads one JSON request on stdin, writes one JSON response on stdout. |
| `analyze-image --version`, `-V` | Prints `analyze-image 0.1.0 contract 1`. |

Exit codes: `0` ok, `1` failure, `2` usage/contract error.

## Job mode (`--job`)

Actions (`Contract: 1`, optional `PersonalFolder`, optional `Provider`):
- `Analyze`: `{ "Contract": 1, "Action": "Analyze", "File": "/path/to/img.png", "Prompt": "Describe this image" }`
- `LoadModels`: `{ "Contract": 1, "Action": "LoadModels" }`
- `TestConnection`: `{ "Contract": 1, "Action": "TestConnection" }`
- `ConfigStatus`: returns selected provider, the `Model` in use for that provider, and whether an API key is configured (never returns the key).

## Canary feature matrix

| Canary feature | State |
| --- | --- |
| OpenAI Responses API (`/v1/responses`, `gpt-5.x` `minimal`->`none`, reasoning effort, verbosity, `store: false`) | Implemented |
| OpenAI Legacy Chat Completions (`/v1/chat/completions`) | Implemented |
| Gemini `generateContent` (`inline_data` PNG base64) | Implemented |
| OpenRouter `chat/completions` (`max_tokens: 1024`, `data:image/png;base64,...`) | Implemented |
| JPEG q=90 premultiplied over black for OpenAI; raw file bytes / PNG for Gemini & OpenRouter | Implemented |
| Custom OpenAI base URL (`combine_url`, avoids duplicating endpoint suffix) | Implemented |
| `LoadModels` (case-insensitive sorted IDs), `TestConnection`, `connection_failure` (200-char body cap) | Implemented |
| `suggested_models`, `api_key_page`, `REASONING_EFFORTS`, `VERBOSITY_LEVELS`, `crlf` | Implemented |
| Standalone GUI (region pick, open image, drag & drop, prompt, provider/model settings, copy/save answer) | Implemented |
