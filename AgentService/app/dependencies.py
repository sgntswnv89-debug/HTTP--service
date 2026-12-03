import secrets
from typing import Annotated

from fastapi import Depends, Header, HTTPException, status

from app.config import Settings, get_settings


def verify_internal_token(
    x_internal_token: Annotated[str, Header(alias="X-Internal-Token")],
    settings: Annotated[Settings, Depends(get_settings)],
) -> None:
    if not secrets.compare_digest(
        x_internal_token,
        settings.agent_internal_token,
    ):
        raise HTTPException(
            status_code=status.HTTP_401_UNAUTHORIZED,
            detail="Invalid internal token",
        )
