#!/bin/sh
# Installs Live Wallpaper for the current user (no root needed).
set -e
here=$(cd "$(dirname "$0")" && pwd)
bin="$HOME/.local/bin"
apps="$HOME/.local/share/applications"
icons="$HOME/.local/share/icons/hicolor/scalable/apps"
mkdir -p "$bin" "$apps" "$icons"
install -m 755 "$here/wallpaper-gui" "$bin/wallpaper-gui"
install -m 644 "$here/icon/live-wallpaper.svg" "$icons/live-wallpaper.svg"
# fixed-size pictures left by an older install would be shown instead of the new icon
rm -f "$HOME"/.local/share/icons/hicolor/*x*/apps/live-wallpaper.png
cat > "$apps/wallpaper-gui.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Live Wallpaper
GenericName=Animated Wallpaper Manager
Comment=Browse and apply Wallpaper Engine video, scene and web wallpapers
Exec=$bin/wallpaper-gui
Icon=live-wallpaper
Terminal=false
Categories=Graphics;
Keywords=wallpaper;background;animated;live;video;scene;engine;
StartupNotify=true
StartupWMClass=local.wallpaper.gui
EOF
# The fullscreen helper is optional: without it the wallpaper is not paused for fullscreen windows.
if command -v gcc >/dev/null && command -v wayland-scanner >/dev/null && pkg-config --exists wayland-client; then
    "$here/fullscreen-watch/build.sh" "$bin/wallpaper-fullscreen-watch" \
        || echo "Could not build the fullscreen helper; pause on fullscreen stays off."
else
    echo "gcc, wayland-scanner or libwayland-dev missing: pause on fullscreen stays off."
fi
echo "Installed. Open \"Live Wallpaper\" from your app menu."
