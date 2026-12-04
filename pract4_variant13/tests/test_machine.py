"""Проверки памяти, адресации, копирования и общего пространства команд."""

import unittest
from src.codec import assemble
from src.machine import CELL_BYTES, Machine

DATA = 4096
TARGET = 8192
POINTER = 12000


def load(value, address):
    """Создать команду загрузки константы."""
    return dict(op='load', B=value, C=address)


class MachineTests(unittest.TestCase):
    """Проверить базовые команды и ошибочные обращения к памяти."""

    def test_load(self):
        """Загрузить максимальную константу в указанную ячейку."""
        machine = Machine(assemble([load((1 << 24) - 1, DATA)])).run()
        self.assertEqual(machine.read(DATA), (1 << 24) - 1)

    def test_copy_array(self):
        """Скопировать массив косвенным чтением и записью со смещением."""
        values = [11, 22, 33]
        commands = [load(TARGET, POINTER + CELL_BYTES)]
        for index, value in enumerate(values):
            offset = index * CELL_BYTES
            commands += [load(value, DATA + offset),
                         load(DATA + offset, POINTER),
                         dict(op='read', B=15000, C=POINTER),
                         dict(op='write', B=15000,
                              C=POINTER + CELL_BYTES, D=offset)]
        machine = Machine(assemble(commands)).run()
        self.assertEqual([row['value'] for row in
                          machine.dump(TARGET, TARGET + 16)], values)

    def test_unified_memory(self):
        """Изменение будущего кода должно влиять на декодирование."""
        program = assemble([load(0, 8), load(7, DATA)])
        with self.assertRaisesRegex(ValueError, 'код операции'):
            Machine(program).run()

    def test_memory_bounds(self):
        """Запретить отрицательные и выходящие за память адреса."""
        machine = Machine(b'')
        for address in (-1, len(machine.memory), len(machine.memory) - 1):
            with self.assertRaises(ValueError):
                machine.read(address)
        with self.assertRaises(ValueError):
            Machine(b'123', memory_size=2)

    def test_invalid_dump(self):
        """Не допускать обратный и несогласованный диапазон дампа."""
        for start, end in ((8, 0), (0, 3), (-1, 7)):
            with self.assertRaises(ValueError):
                Machine(b'').dump(start, end)

    def test_empty(self):
        """Пустая программа сохраняет нулевые значения памяти."""
        self.assertEqual(Machine(b'').run().read(0), 0)
