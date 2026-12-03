from typing import Any, Callable

from langchain_core.messages import HumanMessage, SystemMessage

from app.graph.state import LearningState


def build_tutor_node(model: Any) -> Callable[[LearningState], dict[str, str]]:
    def tutor_node(state: LearningState) -> dict[str, str]:
        messages = [
            SystemMessage(
                content=(
                    "你是一名耐心、准确的学习导师。"
                    f"当前学生水平为：{state['learner_level']}。"
                    "请根据学生水平解释问题，并给出一个简短示例。"
                )
            ),
            HumanMessage(content=state["message"]),
        ]
        response = model.invoke(messages)
        return {"final_answer": str(response.content)}

    return tutor_node
