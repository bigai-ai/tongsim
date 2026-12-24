"""A small, synchronous client for OpenAI-compatible chat completion endpoints."""

from __future__ import annotations

import json
from typing import Protocol
from urllib.error import HTTPError, URLError
from urllib.request import Request, urlopen

from ..common.config import LLMConfig


class LLMError(RuntimeError):
    """The model service failed or returned an invalid response."""


class LLMClient(Protocol):
    def complete(self, prompt: str) -> str:
        """Return the assistant text for one prompt."""
        ...


class ChatCompletionClient:
    def __init__(self, config: LLMConfig) -> None:
        self.config = config

    def complete(self, prompt: str) -> str:
        self.config.validate()
        payload = {
            "model": self.config.model,
            "messages": [{"role": "user", "content": prompt}],
            "temperature": self.config.temperature,
            "max_tokens": self.config.max_tokens,
            "stream": False,
        }
        headers = {"Content-Type": "application/json"}
        if self.config.api_key:
            headers["Authorization"] = f"Bearer {self.config.api_key}"
        request = Request(
            self.config.base_url.rstrip("/") + "/chat/completions",
            data=json.dumps(payload).encode("utf-8"),
            headers=headers,
            method="POST",
        )
        try:
            with urlopen(request, timeout=self.config.timeout) as response:
                data = json.load(response)
        except HTTPError as exc:
            # Do not expose provider bodies, prompts, or authorization headers.
            raise LLMError(f"Model service returned HTTP {exc.code}") from None
        except (URLError, TimeoutError, OSError):
            raise LLMError(
                "Model service could not be reached within the configured timeout"
            ) from None
        except (ValueError, UnicodeError):
            raise LLMError("Model service returned invalid JSON") from None
        try:
            content = data["choices"][0]["message"]["content"]
        except (KeyError, IndexError, TypeError):
            raise LLMError("Model response is missing assistant content") from None
        if not isinstance(content, str) or not content.strip():
            raise LLMError("Model response has no assistant text")
        return content


def create_client(config: LLMConfig) -> LLMClient:
    return ChatCompletionClient(config)
