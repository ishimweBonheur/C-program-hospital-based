CC = gcc
.DEFAULT_GOAL := all
PKG_CONFIG ?= pkg-config
CPPFLAGS += -Iinclude $(shell $(PKG_CONFIG) --cflags gtk+-3.0 openssl)
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -g
LDLIBS += $(shell $(PKG_CONFIG) --libs gtk+-3.0 openssl) -lm
SOURCES := $(wildcard src/*.c)
OBJECTS := $(patsubst %.c,build/%.o,$(SOURCES))
TARGET := dist/hospital.exe
.PHONY: all clean rebuild run test gui-test source
.PHONY: report-test
.PHONY: auth-test auth-gui-test users-gui-test
build/test_auth.exe: build/tests/test_auth.o build/src/auth.o
	$(CC) $^ $(LDLIBS) -o $@
auth-test: build/test_auth.exe
	./build/test_auth.exe
build/test_login_ui.exe: build/tests/test_login_ui.o build/src/auth.o
	$(CC) $^ $(LDLIBS) -o $@
auth-gui-test: build/test_login_ui.exe
	G_DEBUG=fatal-warnings ./build/test_login_ui.exe
build/test_users_ui.exe: build/tests/test_users_ui.o $(OBJECTS)
	$(CC) $^ $(LDLIBS) -o $@
users-gui-test: build/test_users_ui.exe
	G_DEBUG=fatal-warnings ./build/test_users_ui.exe
build/test_reports.exe: build/tests/test_reports.o $(OBJECTS)
	$(CC) $^ $(LDLIBS) -o $@
report-test: all build/test_reports.exe
	C:/msys64/ucrt64/bin/python.exe tests/run_reports.py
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
ifneq ($(wildcard tests/test_core.c),)
test: build/test_core.exe
	./build/test_core.exe
else
test: report-test
endif
ifneq ($(wildcard tests/run_gui.py),)
gui-test: all build/test_gui.exe
	C:/msys64/ucrt64/bin/python.exe tests/run_gui.py --log restructure-gui-results.txt
else
gui-test: report-test
endif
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
	tar -czf dist/hospital-source.tar.gz main.c Makefile README.md run.cmd .gitignore include src assets $(wildcard docs tests)
