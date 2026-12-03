from fastapi.testclient import TestClient

from app.config import Settings, get_settings
from app.main import create_app


class FakeGraph:
    def invoke(self, state):
        return {**state, "final_answer": "这是测试导师回答。"}


def settings() -> Settings:
    return Settings(
        agent_internal_token="test-token",
        deepseek_api_key="test-key",
    )


def test_run_agent_success():
    app = create_app(settings=settings(), learning_graph=FakeGraph())
    app.dependency_overrides[get_settings] = settings
    client = TestClient(app)

    response = client.post(
        "/internal/agent/run",
        headers={"X-Internal-Token": "test-token"},
        json={
            "request_id": "req-1",
            "message": "解释二叉树",
            "learner_level": "beginner",
        },
    )

    assert response.status_code == 200
    assert response.json()["request_id"] == "req-1"
    assert response.json()["agent"] == "tutor"
    assert response.json()["message"] == "这是测试导师回答。"


def test_run_agent_rejects_invalid_token():
    app = create_app(settings=settings(), learning_graph=FakeGraph())
    app.dependency_overrides[get_settings] = settings
    client = TestClient(app)

    response = client.post(
        "/internal/agent/run",
        headers={"X-Internal-Token": "wrong-token"},
        json={"request_id": "req-2", "message": "hello"},
    )

    assert response.status_code == 401
