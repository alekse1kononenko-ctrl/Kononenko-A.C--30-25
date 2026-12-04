"""CLI интерпретатора с сохранением JSON-дампа заданного диапазона."""

import argparse
import json
from pathlib import Path
import sys
from .machine import DEFAULT_MEMORY, Machine

SUCCESS = 0
ERROR = 1


def main(argv=None):
    """Исполнить бинарную программу и сохранить значения ячеек в JSON."""
    parser = argparse.ArgumentParser(description='Интерпретатор УВМ')
    parser.add_argument('program', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--start', type=int, required=True)
    parser.add_argument('--end', type=int, required=True)
    parser.add_argument('--memory-size', type=int, default=DEFAULT_MEMORY)
    args = parser.parse_args(argv)
    try:
        machine = Machine(args.program.read_bytes(), args.memory_size).run()
        dump = machine.dump(args.start, args.end)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(dump, indent=2) + '\n',
                               encoding='utf-8')
        print(json.dumps(dump, indent=2))
    except (ValueError, OSError) as error:
        print(f'Ошибка: {error}', file=sys.stderr)
        return ERROR
    return SUCCESS


if __name__ == '__main__':
    sys.exit(main())
