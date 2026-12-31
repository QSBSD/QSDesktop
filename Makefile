CC ?= cc
PREFIX ?= /usr/local
CFLAGS = -Wall -Os $(shell pkg-config --cflags xcb)
LDLIBS = $(shell pkg-config --libs xcb) -lm

TARGET = QSDesktop

all: $(TARGET)

$(TARGET): $(wildcard src/*.c src/*.h)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(wildcard src/*.c) $(LDLIBS)

clean:
	rm -f $(TARGET)

install: $(TARGET)
	install -d $(DESTDIR)$(PREFIX)/bin $(DESTDIR)$(PREFIX)/share/applications $(DESTDIR)$(PREFIX)/share/doc/qsdesktop
	install -m 755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/$(TARGET)
	install -m 644 packaging/qsdesktop.desktop $(DESTDIR)$(PREFIX)/share/applications/qsdesktop.desktop
	install -m 644 LICENSE config.conf.example $(DESTDIR)$(PREFIX)/share/doc/qsdesktop

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/$(TARGET) $(DESTDIR)$(PREFIX)/share/applications/qsdesktop.desktop
	rm -rf $(DESTDIR)$(PREFIX)/share/doc/qsdesktop

.PHONY: all clean install uninstall
