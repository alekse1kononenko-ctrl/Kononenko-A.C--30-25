"""Проверки сложения и сохранения результата в памяти."""

import unittest
from src.codec import assemble
from src.machine import CELL_MASK, Machine

LEFT = 4096
RIGHT = 4104
RESULT = 4112


class AluTests(unittest.TestCase):
    """Проверить ноль, перенос, переполнение и совпадающие адреса."""

    def test_addition(self):
        """Выполнить сложение различных пар 64-битных значений."""
        for left, right in ((0, 0), (15, 27), (255, 1), (CELL_MASK, 1)):
            with self.subTest(left=left, right=right):
                program = assemble([dict(op='add', B=RESULT, C=LEFT, D=RIGHT)])
                machine = Machine(program)
                machine.write(LEFT, left)
                machine.write(RIGHT, right)
                machine.run()
                self.assertEqual(machine.read(RESULT),
                                 (left + right) & CELL_MASK)

    def test_alias(self):
        """При совпадении результата с операндом читать оба до записи."""
        program = assemble([dict(op='load', B=5, C=LEFT),
                            dict(op='add', B=LEFT, C=LEFT, D=LEFT)])
        self.assertEqual(Machine(program).run().read(LEFT), 10)
