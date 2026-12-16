CC ?= cc
PREFIX ?= /usr
BINDIR ?= $(PREFIX)/bin
CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic -D_DEFAULT_SOURCE -Iinclude
TARGET = build/7ktel
MODEMD = build/7ktel-modemd
SIPC5_TEST = build/test-sipc5

.PHONY: all check install clean
all: $(TARGET) $(MODEMD)

$(TARGET): src/7ktel.c
	mkdir -p build
	$(CC) $(CFLAGS) $< -o $@

$(MODEMD): src/7ktel-modemd.c
	mkdir -p build
	$(CC) $(CFLAGS) $< -o $@

$(SIPC5_TEST): tests/test_sipc5.c src/sipc5.c include/7ktel/sipc5.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_sipc5.c src/sipc5.c -o $@

check: all $(SIPC5_TEST)
	sh tests/smoke.sh ./$(TARGET)
	./$(SIPC5_TEST)
	sh tests/test_modemd.sh ./$(MODEMD)

install: all
	install -Dm755 $(TARGET) $(DESTDIR)$(BINDIR)/7ktel
	install -Dm755 $(MODEMD) $(DESTDIR)$(BINDIR)/7ktel-modemd

clean:
	rm -rf build
