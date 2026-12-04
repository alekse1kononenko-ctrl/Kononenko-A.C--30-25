"""Единая байтовая память и цикл исполнения учебной виртуальной машины."""

from .codec import decode

CELL_BYTES = 8
CELL_BITS = 64
CELL_MASK = (1 << CELL_BITS) - 1
DEFAULT_MEMORY = 65536


class Machine:
    """Хранить команды и данные в одном изменяемом массиве байтов."""

    def __init__(self, program, memory_size=DEFAULT_MEMORY):
        """Загрузить двоичную программу начиная с нулевого адреса."""
        if memory_size < len(program) or memory_size not in range(1, 1 << 28):
            raise ValueError('Неверный размер памяти.')
        self.memory = bytearray(memory_size)
        self.memory[:len(program)] = program
        self.program_size = len(program)
        self.pc = 0

    def check_address(self, address):
        """Проверить доступ к полной восьмибайтовой ячейке."""
        if type(address) is not int or address not in range(
                len(self.memory) - CELL_BYTES + 1):
            raise ValueError(f'Адрес данных вне памяти: {address}.')

    def read(self, address):
        """Прочитать беззнаковое 64-битное значение little-endian."""
        self.check_address(address)
        return int.from_bytes(self.memory[address:address + CELL_BYTES],
                              'little')

    def write(self, address, value):
        """Записать 64-битную ячейку, включая область команд."""
        self.check_address(address)
        self.memory[address:address + CELL_BYTES] = (
            value & CELL_MASK).to_bytes(CELL_BYTES, 'little')

    def execute(self, command):
        """Выполнить загрузку, чтение, запись либо сложение."""
        name = command['op']
        if name == 'load':
            self.write(command['C'], command['B'])
        elif name == 'read':
            self.write(command['B'], self.read(self.read(command['C'])))
        elif name == 'write':
            address = self.read(command['C']) + command['D']
            self.write(address, self.read(command['B']))
        elif name == 'add':
            value = self.read(command['C']) + self.read(command['D'])
            self.write(command['B'], value)
        else:
            raise ValueError('Неизвестная команда исполнения.')

    def run(self):
        """Декодировать команды из общей памяти до конца исходного образа."""
        while self.pc < self.program_size:
            command, size = decode(self.memory[:self.program_size], self.pc)
            self.execute(command)
            self.pc += size
        return self

    def dump(self, start, end):
        """Вернуть полные ячейки диапазона с включенной правой границей."""
        self.check_address(start)
        self.check_address(end)
        if end < start or (end - start) % CELL_BYTES:
            raise ValueError('Диапазон должен содержать целые ячейки.')
        return [{'address': address, 'value': self.read(address)}
                for address in range(start, end + 1, CELL_BYTES)]
