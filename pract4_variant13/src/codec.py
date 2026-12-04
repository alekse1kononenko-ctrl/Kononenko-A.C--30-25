"""Двоичное кодирование команд УВМ с порядком байтов little-endian."""

from .spec import BYTE_BITS, OPCODE_BITS, BY_OPCODE, SPECS, validate


def encode(command):
    """Упаковать проверенную команду в 8, 10 или 12 байтов."""
    validate(command)
    opcode, size, layout = SPECS[command['op']]
    word = opcode
    for key, shift, width in layout:
        word |= command[key] << shift
    return word.to_bytes(size, 'little')


def decode(memory, position):
    """Прочитать команду, проверяя код, длину и зарезервированные биты."""
    if position not in range(len(memory)):
        raise ValueError('Адрес команды вне памяти.')
    opcode = memory[position] & ((1 << OPCODE_BITS) - 1)
    if opcode not in BY_OPCODE:
        raise ValueError(f'Неизвестный код операции {opcode}.')
    name = BY_OPCODE[opcode]
    _, size, layout = SPECS[name]
    end = position + size
    if end > len(memory):
        raise ValueError('Неполная команда в конце программы.')
    word = int.from_bytes(memory[position:end], 'little')
    command = {'op': name}
    for key, shift, width in layout:
        command[key] = (word >> shift) & ((1 << width) - 1)
    if encode(command) != bytes(memory[position:end]):
        raise ValueError('Ненулевые зарезервированные биты.')
    return command, size


def assemble(commands):
    """Соединить двоичные команды в исполняемый образ без заголовка."""
    return b''.join(encode(command) for command in commands)
