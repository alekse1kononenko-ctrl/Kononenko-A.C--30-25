"""Командная строка ассемблера УВМ."""

import argparse
import json
from pathlib import Path
import sys
from .assembler import fields, parse

SUCCESS = 0
ERROR = 1


def main(argv=None):
    """Прочитать JSON-программу и показать промежуточные поля."""
    parser = argparse.ArgumentParser(description="УВМ, вариант 13")
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--test", action="store_true")
    args = parser.parse_args(argv)
    try:
        commands = parse(args.source.read_text(encoding="utf-8"))
        if args.test:
            print(json.dumps([fields(c) for c in commands], indent=2))
    except (ValueError, OSError) as error:
        print(f"Ошибка: {error}", file=sys.stderr)
        return ERROR
    return SUCCESS


if __name__ == "__main__":
    sys.exit(main())
