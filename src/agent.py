"""Agent: connects the parser, the tool registry and user confirmation."""
import logging
from typing import Callable

from parser import ParseError, parse_command
from registry import ToolRegistry, ToolError

logger = logging.getLogger(__name__)


class Agent:
    """Handles one text command at a time."""

    def __init__(self, registry: ToolRegistry, confirm: Callable[[str], bool] | None = None) -> None:
        self.registry = registry
        self.confirm = confirm or (lambda: question: False)
    
    def run_task(self, user_input: str) -> str:
        """Run a comand and return text for user. Never raises"""

        try:
            name, args = parse_command(user_input)
            tool = self.registry.get(name)

            if tool.requires_confirmation:
                if not self.confirm(f"Run '{name} with '{args}?"):
                    logger.info("Canceled by user: %s %s", name, args)
                    return "Cancelled."

            result = self.registry.execute(name, args)

        except (ParseError, ToolError) as e:
            logger.warning("Command failed: %r (%s)", user_input, e)
            return f"Error: {e}"

        logger.info("Executed: %s %s -> %s", name, args, result)
        return str(result)
        
        