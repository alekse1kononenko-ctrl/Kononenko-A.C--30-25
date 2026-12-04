"""Разбор JSON-программы в последовательность полей УВМ."""

import json
from .spec import SPECS, validate


def unique_object(pairs):
    """Запретить повторяющиеся ключи объектов JSON."""
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"Повторяющийся ключ {key}.")
        result[key] = value
    return result


def parse(source):
    """Разобрать список команд, проверив каждый элемент программы."""
    commands = json.loads(source, object_pairs_hook=unique_object)
    if not isinstance(commands, list):
        raise ValueError("Программа должна быть массивом JSON.")
    return [dict(validate(command)) for command in commands]


def fields(command):
    """Вернуть поля A, B, C, D в порядке спецификации."""
    validate(command)
    return {"A": SPECS[command["op"]][0],
            **{key: value for key, value in command.items() if key != "op"}}
