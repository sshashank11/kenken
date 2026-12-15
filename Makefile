# Needs raylib (brew install raylib) and SQLite (bundled with macOS and most Linux distros).
CXX ?= c++
RAYLIB_PREFIX ?= $(shell brew --prefix raylib 2>/dev/null || echo /usr/local)
CXXFLAGS ?= -O2 -Wall -Wextra
LDLIBS = -L$(RAYLIB_PREFIX)/lib -lraylib -lsqlite3

kenken: main.cpp $(wildcard */*.hpp)
	$(CXX) -std=c++20 -pthread $(CXXFLAGS) -I$(RAYLIB_PREFIX)/include main.cpp -o $@ $(LDLIBS)

test:
	python3 tests/run.py

run: kenken
	./kenken

.PHONY: test run
