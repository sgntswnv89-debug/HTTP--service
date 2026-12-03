# AgentService V0.3

The internal Python service uses LangChain for the DeepSeek model integration
and LangGraph for the `START -> tutor -> END` learning workflow.

## Run

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
cp .env.example .env
uvicorn app.main:create_app --factory --host 127.0.0.1 --port 8000
```

Run these commands from the `AgentService` directory.

`AGENT_INTERNAL_TOKEN` must have the same value as the C++ gateway's token.
