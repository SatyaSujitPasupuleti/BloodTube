.PHONY: test test-core test-tools test-macos build eval-build regression parity stats

test: test-core test-tools
ifeq ($(shell uname -s),Darwin)
test: test-macos
endif

test-core:
	python3 eval/core.py

test-tools:
	python3 -m unittest discover -s tests -v

test-macos:
	./eval/check.sh

build:
	python3 desktop/build.py

eval-build:
	python3 desktop/build.py --eval-player

regression:
	./eval/verify.sh desktop

parity:
	python3 eval/parity.py

stats:
	python3 scripts/code_share.py
