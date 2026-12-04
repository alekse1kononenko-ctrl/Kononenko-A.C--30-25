"""Командная строка ассемблера УВМ."""

import argparse
import json
from pathlib import Path
import sys
from .assembler import fields, parse
from .codec import assemble

SUCCESS = 0
ERROR = 1


def main(argv=None):
    """Собрать бинарный файл и показать поля либо байты в тестовом режиме."""
    parser = argparse.ArgumentParser(description='УВМ, вариант 13')
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--test', action='store_true')
    parser.add_argument('--ir', action='store_true')
    args = parser.parse_args(argv)
    try:
        commands = parse(args.source.read_text(encoding='utf-8'))
        if args.ir:
            print(json.dumps([fields(c) for c in commands], indent=2))
        else:
            data = assemble(commands)
            args.output.parent.mkdir(parents=True, exist_ok=True)
            args.output.write_bytes(data)
            print(f'Размер: {len(data)} байт')
            if args.test:
                print(', '.join(f'0x{byte:02X}' for byte in data))
    except (ValueError, OSError) as error:
        print(f'Ошибка: {error}', file=sys.stderr)
        return ERROR
    return SUCCESS


if __name__ == '__main__':
    sys.exit(main())
