from typing import TypedDict


class LearningState(TypedDict):
    request_id: str
    run_id: str
    message: str
    learner_level: str
    final_answer: str
