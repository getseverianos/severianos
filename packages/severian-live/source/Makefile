# Only libwayland is needed. -ffast-math: nothing here has to be exact.
CFLAGS ?= -O2
sevlive: sevlive.c scenes.h atlas.h layer-shell.h layer-shell.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 -Wall -Wextra -Wno-missing-field-initializers -ffast-math -o $@ sevlive.c layer-shell.c $(LDFLAGS) -lwayland-client -lwayland-cursor -lm
layer-shell.h: wlr-layer-shell-unstable-v1.xml
	wayland-scanner client-header $< $@
layer-shell.c: wlr-layer-shell-unstable-v1.xml
	wayland-scanner private-code $< $@
