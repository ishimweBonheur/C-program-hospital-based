CC = gcc
PKG_CONFIG ?= pkg-config
CPPFLAGS += -Iinclude $(shell $(PKG_CONFIG) --cflags gtk+-3.0)
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -g
LDLIBS += $(shell $(PKG_CONFIG) --libs gtk+-3.0) -lm
SOURCES := main.c $(wildcard src/*/*.c)
OBJECTS := $(patsubst %.c,build/%.o,$(SOURCES))
TARGET := dist/windows/hospital.exe
.PHONY: all clean rebuild run test
all: $(TARGET)
$(TARGET): $(OBJECTS)
	@mkdir -p $(@D)
	$(CC) $(OBJECTS) $(LDLIBS) -o $@
build/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@
-include $(OBJECTS:.o=.d)
clean:
	rm -rf build
	rm -f $(TARGET)
rebuild: clean
	$(MAKE) all
run: all
	./$(TARGET)
CORE := src/patients/patients.c src/doctors/doctors.c src/appointments/appointments.c src/medical/medical.c src/admissions/admissions.c src/billing/billing.c src/billing/insurance.c src/billing/discounts.c src/history/history.c src/reports/reports.c src/storage/storage.c src/utils/validation.c src/utils/date_utils.c
build/test_core.exe: tests/test_core.c $(CORE) $(wildcard include/*.h src/*/*.h)
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_core.c $(CORE) $(LDLIBS) -o $@
test: build/test_core.exe
	./build/test_core.exe
GUI_SOURCES := $(filter-out main.c src/app/app.c,$(SOURCES))
build/test_gui.exe: tests/test_gui.c $(GUI_SOURCES) $(wildcard include/*.h src/*/*.h)
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_gui.c $(GUI_SOURCES) $(LDLIBS) -o $@
