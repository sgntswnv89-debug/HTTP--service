# LearningServer V0.1

LearningServer is the first AI Gateway application built on Kama-HTTPServer. It
accepts a small, stable HTTP contract and delegates model-specific work to an
`LLMClient` implementation.

## Configuration

```bash
export DEEPSEEK_API_KEY="your-api-key"
# Optional:
export DEEPSEEK_BASE_URL="https://api.deepseek.com"
export DEEPSEEK_MODEL="deepseek-v4-flash"
```

## Build and run

Build the `learning_server` CMake target, then run:

```bash
./learning_server -p 8080
```

## Chat API

```bash
curl -X POST http://127.0.0.1:8080/api/chat \
  -H 'Content-Type: application/json' \
  -d '{"message":"Explain RAII with a short example."}'
```

An optional `system_prompt` string can be supplied alongside `message`.
