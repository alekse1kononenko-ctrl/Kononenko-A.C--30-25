"""Проверки готовых программ и обоих интерфейсов командной строки."""

import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from src.assembler import parse
from src.codec import assemble
from src.machine import Machine

ROOT = Path(__file__).resolve().parents[1]
SUCCESS = 0
ERROR = 1


def example(name):
    """Собрать и исполнить реальный пример из каталога examples."""
    source = (ROOT / 'examples' / f'{name}.json').read_text()
    return Machine(assemble(parse(source))).run()


def invoke(module, *arguments):
    """Запустить приложение отдельным процессом и получить его потоки."""
    return subprocess.run([sys.executable, '-m', module, *map(str, arguments)],
                          cwd=ROOT, capture_output=True, check=False)


class ExampleTests(unittest.TestCase):
    """Проверить все векторы, копирование и команды запуска."""

    def test_vectors(self):
        """Все три вектора имеют девять правильных сумм в новой области."""
        cases = {'vectors_a': [10] * 9,
                 'vectors_b': [0, 3, 6, 110, 256, 512, 1500, 65536, 16777216],
                 'vectors_c': [105, 100, 95, 90, 85, 80, 75, 70, 65]}
        for name, expected in cases.items():
            with self.subTest(name=name):
                machine = example(name)
                self.assertEqual([r['value'] for r in
                                  machine.dump(12288, 12352)], expected)
                for i in range(9):
                    self.assertEqual(machine.read(12288 + i * 8),
                                     machine.read(4096 + i * 8) +
                                     machine.read(8192 + i * 8))

    def test_copy_and_alu(self):
        """Готовые примеры этапов 3 и 4 дают ожидаемые дампы."""
        self.assertEqual([r['value'] for r in example('copy').dump(8192, 8208)],
                         [11, 22, 33])
        self.assertEqual(example('addition').read(4112), 42)

    def test_cli_pipeline(self):
        """Создать настоящий бинарный файл и JSON-дамп обоими CLI."""
        with tempfile.TemporaryDirectory() as folder:
            binary = Path(folder) / 'program.bin'
            dump = Path(folder) / 'dump.json'
            result = invoke('src.main', 'examples/vectors_b.json', binary,
                            '--test')
            self.assertEqual(result.returncode, SUCCESS, result.stderr)
            self.assertEqual(len(binary.read_bytes()), 252)
            result = invoke('src.interpreter', binary, dump,
                            '--start', 12288, '--end', 12352)
            self.assertEqual(result.returncode, SUCCESS, result.stderr)
            self.assertEqual(json.loads(dump.read_text())[-1]['value'],
                             16777216)

    def test_ir(self):
        """Режим этапа 1 показывает поля без создания бинарного файла."""
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'unused.bin'
            result = invoke('src.main', 'examples/specification.json', path,
                            '--ir', '--test')
            self.assertEqual(result.returncode, SUCCESS)
            self.assertEqual(json.loads(result.stdout)[0]['A'], 27)
            self.assertFalse(path.exists())

    def test_cli_errors(self):
        """Ошибка исходника или бинарного образа возвращает код 1."""
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / 'bad.json'
            output = Path(folder) / 'output'
            source.write_text('[] garbage')
            result = invoke('src.main', source, output)
            self.assertEqual(result.returncode, ERROR)
            self.assertFalse(output.exists())
            source.write_bytes(b'\x00')
            result = invoke('src.interpreter', source, output,
                            '--start', 0, '--end', 0)
            self.assertEqual(result.returncode, ERROR)
            self.assertFalse(output.exists())
