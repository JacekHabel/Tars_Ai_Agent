from datetime import datetime
import json
import urllib.error
import urllib.request

import pytest

from registry import ToolError
from tools import build_registry


@pytest.fixture
def registry():
    return build_registry()


def test_get_date_time_return_valid_iso_datetime(registry):
    result = registry.execute("get_date_time", {})
    datetime.fromisoformat(result)


def test_add_numbers(registry):
    assert registry.execute("add_numbers", {"a": 2, "b": 3}) == 5


def test_add_numbers_accepts_floats(registry):
    assert registry.execute("add_numbers", {"a": 0.5, "b": 0.25}) == 0.75


def test_get_date_time_rejects_arguments(registry):
    with pytest.raises(ToolError):
        registry.execute("get_date_time", {"banana": True})


def test_both_tools_are_registered(registry):
    with pytest.raises(ValueError):
        # registering the same name twice must fail, so both exist
        from registry import Tool
        registry.register(Tool("get_time", "x", {}, lambda: None))
        registry.register(Tool("add_numbers", "x", {}, lambda: None))


def test_get_sensor_data_returns_readings(registry, monkeypatch):
    fake_data = {
        "temperature_c": 22.5,
        "humidity_percent": 45.0,
        "pressure_hpa": 1013.2,
        "uptime_ms": 12000,
    }

    # mock http response from esp32
    class FakeResponse:
        def read(self):
            return json.dumps(fake_data).encode("utf-8")

        def __enter__(self):
            return self

        def __exit__(self, *args):
            pass

    monkeypatch.setattr(urllib.request, "urlopen", lambda url, timeout=3: FakeResponse())

    result = registry.execute("get_sensor_data", {})
    assert result == fake_data


def test_get_sensor_data_network_error_raises_tool_error(registry, monkeypatch):
    # simulate unreachable esp32
    def fail_urlopen(url, timeout=3):
        raise urllib.error.URLError("connection refused")

    monkeypatch.setattr(urllib.request, "urlopen", fail_urlopen)

    with pytest.raises(ToolError):
        registry.execute("get_sensor_data", {})


def test_get_sensor_data_rejects_arguments(registry):
    with pytest.raises(ToolError):
        registry.execute("get_sensor_data", {"banana": True})