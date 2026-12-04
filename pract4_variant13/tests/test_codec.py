"""Точные байтовые последовательности из спецификации варианта 13."""

from pathlib import Path
import unittest
from src.assembler import parse
from src.codec import assemble, decode, encode

ROOT = Path(__file__).resolve().parents[1]
EXPECTED = (
    '1B DF 01 00 07 00 00 00',
    'F2 36 01 00 A8 1B 00 00',
    '25 E5 00 00 B8 1D 00 80 77 00',
    '6C 07 00 00 90 1A 00 80 FC 00 00 00',
)


class CodecTests(unittest.TestCase):
    """Проверить эталоны, обратимость и поврежденные команды."""

    def test_exact_bytes(self):
        """Получить все четыре эталона без отличий ни в одном байте."""
        commands = parse((ROOT / 'examples/specification.json').read_text())
        for command, expected in zip(commands, EXPECTED):
            self.assertEqual(encode(command), bytes.fromhex(expected))
            self.assertEqual(decode(encode(command), 0)[0], command)
        self.assertEqual(len(assemble(commands)), 38)

    def test_invalid_binary(self):
        """Отклонять неизвестную, усеченную и поврежденную команду."""
        for data in (b'', b'\x00', b'\x1b',
                     bytes.fromhex('1B 00 00 00 00 00 00 80')):
            with self.assertRaises(ValueError):
                decode(data, 0)

    def test_empty(self):
        """Пустая программа кодируется без байтов."""
        self.assertEqual(assemble([]), b'')
