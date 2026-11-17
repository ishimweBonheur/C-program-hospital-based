CC = gcc
PKG_CONFIG ?= pkg-config
CPPFLAGS += -Iinclude $(shell $(PKG_CONFIG) --cflags gtk+-3.0)
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -g
LDLIBS += $(shell $(PKG_CONFIG) --libs gtk+-3.0) -lm
SOURCES := $(wildcard src/*.c)
OBJECTS := $(patsubst %.c,build/%.o,$(SOURCES))
TARGET := dist/hospital.exe
.PHONY: all clean rebuild run test gui-test source
all: $(TARGET)
$(TARGET): build/main.o $(OBJECTS)
	@mkdir -p $(@D)
	$(CC) $^ $(LDLIBS) -o $@
build/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@
-include build/main.d $(OBJECTS:.o=.d) build/tests/test_core.d build/tests/test_gui.d
build/test_core.exe: build/tests/test_core.o $(OBJECTS)
	$(CC) $^ $(LDLIBS) -o $@
build/test_gui.exe: build/tests/test_gui.o $(OBJECTS)
	$(CC) $^ $(LDLIBS) -o $@
test: build/test_core.exe
	./build/test_core.exe
gui-test: all build/test_gui.exe
	C:/msys64/ucrt64/bin/python.exe tests/run_gui.py --log restructure-gui-results.txt
run: all
	./$(TARGET)
clean:
	rm -rf build
	rm -f $(TARGET)
rebuild: clean
	$(MAKE) all
# Source-only submission; runtime data, exports, binaries and editor state stay local.
source:
	@mkdir -p dist
	tar -czf dist/hospital-source.tar.gz main.c Makefile README.md run.cmd .gitignore include src assets docs tests
