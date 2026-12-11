"""Tools avaliable for agent"""

from datetime import datetime
import json
import os
from typing import Any
import urllib.request

from registry import ToolRegistry, Tool

# default esp32-c3 sensor url (can be overridden via env)
SENSOR_URL = os.getenv("TARS_SENSOR_URL", "http://tars-sensor.local/api/sensor")

def get_date_time() -> str:
    """Return the current local date and time in ISO 8601 format."""
    return datetime.now().isoformat(timespec="seconds")

def add_numbers(a: float, b: float) -> float:
    """Return the sum of two numbers."""
    return a + b

def get_sensor_data() -> dict[str, Any]:
    """Get current temperature, humidity, and pressure readings from the ESP32 sensor."""
    # fetch and parse sensor json
    with urllib.request.urlopen(SENSOR_URL, timeout=3) as response:
        return json.loads(response.read().decode("utf-8"))

def build_registry() -> ToolRegistry:
    """Create a registry with all available tools."""
    registry = ToolRegistry()
    
    registry.register(Tool(
        name="get_date_time",
        description="Get the current local date and time.",
        parameters={
            "type": "object",
            "properties": {},
            "additionalProperties": False,
        },
        func=get_date_time,
    ))

    registry.register(Tool(
        name="add_numbers",
        description="Add two numbers.",
        parameters={
            "type": "object",
            "properties": {
                "a": {"type": "number"},
                "b": {"type": "number"},
            },
            "required": ["a", "b"],
            "additionalProperties": False,
        },
        func=add_numbers,
    ))

    registry.register(Tool(
        name="get_sensor_data",
        description="Get current temperature, humidity, and pressure readings from the ESP32 sensor.",
        parameters={
            "type": "object",
            "properties": {},
            "additionalProperties": False,
        },
        func=get_sensor_data,
    ))
    return registry