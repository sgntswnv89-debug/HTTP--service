from pydantic import BaseModel, Field


class AgentRunRequest(BaseModel):
    request_id: str = Field(min_length=1, max_length=128)
    message: str = Field(min_length=1, max_length=20000)
    learner_level: str = Field(default="beginner", min_length=1, max_length=64)


class AgentRunResponse(BaseModel):
    request_id: str
    run_id: str
    agent: str = "tutor"
    message: str


class HealthResponse(BaseModel):
    status: str = "ok"
    service: str = "agent-service"
    version: str = "0.3.0"
