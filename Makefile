CXX ?= g++
CXXFLAGS ?= -O1 -g -Wall -Wextra -Wpedantic
SOURCES := main.cpp play/BoardNavigation.cpp play/Terminal.cpp
OBJECTS := $(SOURCES:%.cpp=bin/%.o)
ifeq ($(shell uname -s),Darwin)
RAYLIB_PREFIX ?= $(shell brew --prefix raylib)
LDLIBS := -L$(RAYLIB_PREFIX)/lib -lraylib -lsqlite3
else
RAYLIB_PREFIX ?= .deps/linux
LDLIBS := $(RAYLIB_PREFIX)/lib/libraylib.a -L.deps/linux/lib -lsqlite3 -ldl -lm
endif
CPPFLAGS += -I$(RAYLIB_PREFIX)/include

.PHONY: exe run test clean
exe: bin/main

bin/main: $(OBJECTS)
	$(CXX) $(LDFLAGS) -pthread $^ -o $@ $(LDLIBS)

bin/%.o: %.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -pthread -MMD -MP -c $< -o $@

-include $(OBJECTS:.o=.d)

run: exe
	./bin/main

test:
	python3 tests/run.py

clean:
	rm -f bin/main $(OBJECTS) $(OBJECTS:.o=.d)
