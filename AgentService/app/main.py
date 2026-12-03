import logging

from fastapi import FastAPI
from langchain_deepseek import ChatDeepSeek

from app.api.agent import router as agent_router
from app.api.health import router as health_router
from app.config import Settings, get_settings
from app.graph.learning_graph import build_learning_graph


def create_app(
    settings: Settings | None = None,
    learning_graph=None,
) -> FastAPI:
    resolved_settings = settings or get_settings()
    if learning_graph is None:
        model = ChatDeepSeek(
            model=resolved_settings.deepseek_model,
            api_key=resolved_settings.deepseek_api_key,
            temperature=0,
            timeout=resolved_settings.agent_model_timeout_seconds,
            max_retries=0,
        )
        learning_graph = build_learning_graph(model)

    app = FastAPI(title="Adaptive Learning Agent Service", version="0.3.0")
    app.state.learning_graph = learning_graph
    app.include_router(health_router)
    app.include_router(agent_router)
    return app


logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s %(levelname)s %(name)s %(message)s",
)
