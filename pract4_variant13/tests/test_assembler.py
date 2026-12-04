"""Проверки входного языка JSON и полей промежуточного представления."""

import json
from pathlib import Path
import unittest
from src.assembler import fields, parse
from src.spec import SPECS

ROOT = Path(__file__).resolve().parents[1]


class AssemblerTests(unittest.TestCase):
    """Проверить спецификацию и отказы на неверном вводе."""

    def test_specification(self):
        """Все примеры дают требуемые поля спецификации."""
        commands = parse((ROOT / 'examples/specification.json').read_text())
        expected = [dict(A=27, B=958, C=14), dict(A=114, B=621, C=885),
                    dict(A=37, B=458, C=951, D=239),
                    dict(A=108, B=14, C=850, D=505)]
        self.assertEqual(list(map(fields, commands)), expected)

    def test_invalid_json(self):
        """Не принимать неверный JSON, повторные ключи и неверные поля."""
        cases = ('{', '{}', '[1]', '[{"op":"x"}]',
                 '[{"op":"load","B":0,"B":1,"C":0}]',
                 '[{"op":"load","B":true,"C":0}]',
                 '[{"op":"load","B":1.0,"C":0}]',
                 '[{"op":"load","B":1}]',
                 '[{"op":"load","B":1,"C":0,"X":0}]')
        for source in cases:
            with self.subTest(source=source):
                with self.assertRaises(ValueError):
                    parse(source)

    def test_field_bounds(self):
        """Проверить минимум, максимум и выход за границы каждого поля."""
        for name, (_, _, layout) in SPECS.items():
            valid = {'op': name, **{key: 0 for key, _, _ in layout}}
            for key, _, width in layout:
                for value in (0, (1 << width) - 1):
                    parse(json.dumps([{**valid, key: value}]))
                for value in (-1, 1 << width, None, '1'):
                    with self.assertRaises(ValueError):
                        parse(json.dumps([{**valid, key: value}]))

    def test_empty(self):
        """Пустая программа допустима."""
        self.assertEqual(parse('[]'), [])
