PYTHON ?= python3

.PHONY: check test examples

check:
	$(PYTHON) -m compileall -q src tests

test:
	$(PYTHON) -m unittest discover -s tests -v

examples:
	$(PYTHON) -m src.main examples/vectors_a.json build/vectors_a.bin
	$(PYTHON) -m src.interpreter build/vectors_a.bin build/a.json --start 12288 --end 12352
	$(PYTHON) -m src.main examples/vectors_b.json build/vectors_b.bin
	$(PYTHON) -m src.interpreter build/vectors_b.bin build/b.json --start 12288 --end 12352
	$(PYTHON) -m src.main examples/vectors_c.json build/vectors_c.bin
	$(PYTHON) -m src.interpreter build/vectors_c.bin build/c.json --start 12288 --end 12352
