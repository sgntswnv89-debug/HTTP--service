from functools import lru_cache

from pydantic import Field
from pydantic_settings import BaseSettings, SettingsConfigDict


class Settings(BaseSettings):
    model_config = SettingsConfigDict(env_file=".env", extra="ignore")

    agent_host: str = "127.0.0.1"
    agent_port: int = Field(default=8000, ge=1, le=65535)
    agent_internal_token: str = Field(min_length=1)
    deepseek_api_key: str = Field(min_length=1)
    deepseek_model: str = "deepseek-v4-flash"
    agent_model_timeout_seconds: float = Field(default=60, gt=0)


@lru_cache
def get_settings() -> Settings:
    return Settings()
