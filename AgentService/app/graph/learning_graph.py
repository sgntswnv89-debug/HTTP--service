from typing import Any

from langgraph.graph import END, START, StateGraph

from app.graph.state import LearningState
from app.graph.tutor import build_tutor_node


def build_learning_graph(model: Any) -> Any:
    builder = StateGraph(LearningState)
    builder.add_node("tutor", build_tutor_node(model))
    builder.add_edge(START, "tutor")
    builder.add_edge("tutor", END)
    return builder.compile()
