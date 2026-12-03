from langchain_core.messages import AIMessage

from app.graph.learning_graph import build_learning_graph


class FakeModel:
    def invoke(self, messages):
        assert "beginner" in messages[0].content
        assert messages[1].content == "什么是二叉树？"
        return AIMessage(content="二叉树是每个节点最多有两个子节点的树。")


def test_learning_graph_runs_tutor_node():
    graph = build_learning_graph(FakeModel())
    result = graph.invoke(
        {
            "request_id": "req-test",
            "run_id": "run-test",
            "message": "什么是二叉树？",
            "learner_level": "beginner",
            "final_answer": "",
        }
    )

    assert result["final_answer"].startswith("二叉树")
