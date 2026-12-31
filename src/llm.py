"""Client for the Ollama HTTP API."""

from typing import Any 

import requests

class LLMError(Exception):
    """Raised when the language model cannot be reached or answers badly."""


class OllamaClient:
    """Sends chat requests to a local Ollama server."""

    def __init__(self, host: str, model:str, timeout: float = 120) -> None:
        self.host = host.rstrip("/")
        self.model = model
        self.timeout = timeout

    def chat(
        self,
        messages: list[dict[str, Any]],
        tools: list[dict[str, Any]] | None = None
    ) -> dict[str, Any]:
        """Send the conversation and return the assistant message (a dict)."""
        
        payload: dict[str, Any] = {
            "model": self.model,
            "messages": messages,
            "stream": False,
            "think": False
        }
        if tools:
            payload["tools"] = tools

        try:
            response = requests.post(
                f"{self.host}/api/chat", json=payload, timeout=self.timeout
            )
            response.raise_for_status()
            return response.json()["message"]
        except requests.exceptions.Timeout:
            raise LLMError(f"Ollama did not answer within {self.timeout:.0f} s.")
        except requests.exceptions.ConnectionError:
            raise LLMError(f"Cannot connect to Ollama at {self.host}.")
        except requests.exceptions.HTTPError as e:
            raise LLMError(f"Ollama returned an error: {e}")
        except (ValueError, KeyError):
            raise LLMError("Ollama sent an unexpected response.")

    
