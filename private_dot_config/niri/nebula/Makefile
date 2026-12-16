BUILD ?= build
PACKAGES = gtk-layer-shell-0 gtk+-3.0 epoxy wayland-client
PROTOCOLS = $(shell pkg-config --variable=pkgdatadir wayland-protocols)
IDLE = $(PROTOCOLS)/staging/ext-idle-notify/ext-idle-notify-v1.xml

$(BUILD)/nebula: nebula.c cloud.c cloud.h $(BUILD)/idle.c $(BUILD)/idle.h
	$(CC) -O2 -Wall -Wextra -Wno-unused-parameter -I$(BUILD) \
	    nebula.c cloud.c $(BUILD)/idle.c -o $@ \
	    $$(pkg-config --cflags --libs $(PACKAGES))

$(BUILD)/idle.c: $(IDLE)
	mkdir -p $(BUILD)
	wayland-scanner private-code $< $@

$(BUILD)/idle.h: $(IDLE)
	mkdir -p $(BUILD)
	wayland-scanner client-header $< $@

LOCK_PACKAGES = wayland-client wayland-egl epoxy gdk-pixbuf-2.0
LAYER = $(PLUGIN)/wlr-layer-shell-unstable-v1.xml
XDG = $(PROTOCOLS)/stable/xdg-shell/xdg-shell.xml

.PHONY: lock
lock: $(BUILD)/nebula-lock

$(BUILD)/nebula-lock: lock.c cloud.c cloud.h $(BUILD)/layer.h \
                      $(BUILD)/layer.c $(BUILD)/xdg.c
	$(CC) -O2 -Wall -Wextra -Wno-unused-parameter -I$(BUILD) \
	    lock.c cloud.c $(BUILD)/layer.c $(BUILD)/xdg.c -o $@ \
	    $$(pkg-config --cflags --libs $(LOCK_PACKAGES))

$(BUILD)/layer.h: $(LAYER)
	mkdir -p $(BUILD)
	wayland-scanner client-header $< $@

$(BUILD)/layer.c: $(LAYER)
	mkdir -p $(BUILD)
	wayland-scanner private-code $< $@

$(BUILD)/xdg.c: $(XDG)
	mkdir -p $(BUILD)
	wayland-scanner private-code $< $@
