"""Поля и размеры команд варианта 13."""

OPCODE_BITS = 7
BYTE_BITS = 8
SPECS = {
    "load": (27, 8, (("B", 7, 24), ("C", 31, 28))),
    "read": (114, 8, (("B", 7, 28), ("C", 35, 28))),
    "write": (37, 10, (("B", 7, 28), ("C", 35, 28), ("D", 63, 12))),
    "add": (108, 12, (("B", 7, 28), ("C", 35, 28), ("D", 63, 28))),
}
BY_OPCODE = {spec[0]: name for name, spec in SPECS.items()}


def validate(command):
    """Проверить мнемонику, состав полей и диапазоны целых чисел."""
    if not isinstance(command, dict):
        raise ValueError("Команда должна быть объектом JSON.")
    name = command.get("op")
    if not isinstance(name, str) or name not in SPECS:
        raise ValueError("Неизвестная команда.")
    fields = SPECS[name][2]
    if set(command) != {"op", *(field[0] for field in fields)}:
        raise ValueError(f"Неверный набор полей команды {name}.")
    for key, shift, width in fields:
        value = command[key]
        if type(value) is not int or value not in range(1 << width):
            raise ValueError(f"Поле {key}: требуется целое от 0 до "
                             f"{(1 << width) - 1}.")
    return command
