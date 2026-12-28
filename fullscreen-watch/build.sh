#!/bin/sh
# Builds wallpaper-fullscreen-watch into ~/.local/bin. Needs gcc, wayland-scanner, libwayland-dev.
set -e
cd "$(dirname "$0")"
for p in ext-foreign-toplevel-list-v1 cosmic-toplevel-info-unstable-v1; do
    wayland-scanner client-header $p.xml $p.h
    wayland-scanner private-code $p.xml $p.c
done
gcc -O2 -Wall -Wextra -o "${1:-$HOME/.local/bin/wallpaper-fullscreen-watch}" main.c \
    ext-foreign-toplevel-list-v1.c cosmic-toplevel-info-unstable-v1.c $(pkg-config --cflags --libs wayland-client)
