CC ?= cc
PREFIX ?= /usr
BINDIR ?= $(PREFIX)/bin
CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic -D_DEFAULT_SOURCE -Iinclude
TARGET = build/7ktel
SIPC5_TEST = build/test-sipc5
SRC = src/7ktel.c
SIPC5_SRC = src/sipc5.c

.PHONY: all check install clean
all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

$(SIPC5_TEST): tests/test_sipc5.c $(SIPC5_SRC) include/7ktel/sipc5.h
	mkdir -p build
	$(CC) $(CFLAGS) tests/test_sipc5.c $(SIPC5_SRC) -o $(SIPC5_TEST)

check: $(TARGET) $(SIPC5_TEST)
	sh tests/smoke.sh ./$(TARGET)
	./$(SIPC5_TEST)

install: $(TARGET)
	install -Dm755 $(TARGET) $(DESTDIR)$(BINDIR)/7ktel

clean:
	rm -rf build
