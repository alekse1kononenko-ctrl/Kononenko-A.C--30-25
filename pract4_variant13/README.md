# Практическая работа № 3. Вариант 13

Ассемблер и интерпретатор учебной виртуальной машины.

## Этап 1

Язык - массив JSON-объектов. Поле `op`: `load`, `read`, `write`, `add`.
Поля `B`, `C`, `D` - целые беззнаковые значения по спецификации.
Примеры всех команд: `examples/specification.json`.

Проверка: `python3 -m unittest discover -s tests -v`.
Промежуточное представление:
`python3 -m src.main examples/specification.json build/spec.bin --test`.
