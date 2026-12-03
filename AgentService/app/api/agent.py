import logging
from typing import Annotated, Any
from uuid import uuid4

from fastapi import APIRouter, Depends, Request
from fastapi.responses import JSONResponse

from app.dependencies import verify_internal_token
from app.schemas import AgentRunRequest, AgentRunResponse


logger = logging.getLogger(__name__)
router = APIRouter()


def get_learning_graph(request: Request) -> Any:
    return request.app.state.learning_graph


@router.post(
    "/internal/agent/run",
    response_model=AgentRunResponse,
    dependencies=[Depends(verify_internal_token)],
)
def run_agent(
    request: AgentRunRequest,
    graph: Annotated[Any, Depends(get_learning_graph)],
) -> AgentRunResponse | JSONResponse:
    run_id = str(uuid4())
    try:
        result = graph.invoke(
            {
                "request_id": request.request_id,
                "run_id": run_id,
                "message": request.message,
                "learner_level": request.learner_level,
                "final_answer": "",
            }
        )
        logger.info(
            "request_id=%s run_id=%s agent=tutor status=success",
            request.request_id,
            run_id,
        )
        return AgentRunResponse(
            request_id=request.request_id,
            run_id=run_id,
            agent="tutor",
            message=result["final_answer"],
        )
    except Exception:
        logger.exception(
            "request_id=%s run_id=%s agent=tutor status=failed",
            request.request_id,
            run_id,
        )
        return JSONResponse(
            status_code=502,
            content={
                "request_id": request.request_id,
                "error": {
                    "code": "AGENT_EXECUTION_FAILED",
                    "message": "Agent execution failed",
                },
            },
        )
