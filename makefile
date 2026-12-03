BUILD_DIR ?= build
BUILD_TYPE ?= Release
JOBS ?= 4
PORT ?= 8080

.PHONY:  all configure build run clean rebuild agent-install agent-run agent-test

all: build

configure:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

build: configure
	cmake --build $(BUILD_DIR) --target learning_server -j$(JOBS)

run: build
	@if [ -f .env ]; then \
		set -a; . ./.env; set +a; \
	fi; \
	./$(BUILD_DIR)/learning_server -p $(PORT)

clean:
	cmake -E remove_directory $(BUILD_DIR)

rebuild: clean build

agent-install:
	python3 -m venv AgentService/.venv
	AgentService/.venv/bin/pip install -r AgentService/requirements.txt

agent-run:
	cd AgentService && .venv/bin/uvicorn app.main:create_app --factory --host 127.0.0.1 --port 8000

agent-test:
	cd AgentService && PYTHONPATH=. .venv/bin/python -m pytest -q