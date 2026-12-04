#!/bin/sh
set -u
cd "$(dirname "$0")" || exit 1
python_command=${PYTHON:-python3}
mkdir -p build
while :; do
    printf '\nУВМ, вариант 13\n1 - Поля команд\n2 - Эталонные байты\n'
    printf '3 - Копирование\n4 - Сложение\n5 - Три вектора\n6 - Тесты\n0 - Выход\n'
    read -r choice || exit 0
    case "$choice" in
        1) "$python_command" -m src.main examples/specification.json build/spec.bin --ir --test ;;
        2) "$python_command" -m src.main examples/specification.json build/spec.bin --test ;;
        3) "$python_command" -m src.main examples/copy.json build/copy.bin &&
           "$python_command" -m src.interpreter build/copy.bin build/copy.json --start 8192 --end 8208 ;;
        4) "$python_command" -m src.main examples/addition.json build/add.bin &&
           "$python_command" -m src.interpreter build/add.bin build/add.json --start 4112 --end 4112 ;;
        5) for name in vectors_a vectors_b vectors_c; do
               "$python_command" -m src.main "examples/$name.json" "build/$name.bin" &&
               "$python_command" -m src.interpreter "build/$name.bin" "build/$name.json" \
                   --start 12288 --end 12352
           done ;;
        6) "$python_command" -m unittest discover -s tests -v ;;
        0) exit 0 ;;
        *) echo 'Выберите пункт от 0 до 6.' ;;
    esac
 done
