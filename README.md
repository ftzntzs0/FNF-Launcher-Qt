# FNF V-Slice Mod Launcher (Qt6)

## Dependencies (Arch / pacman)

```bash
sudo pacman -S --needed base-devel cmake qt6-base
```

## Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

Run it directly:

```bash
./build/FNFVsliceLauncher
```

## Install system-wide

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build -j$(nproc)
sudo cmake --install build
```

## Build an AppImage

Grab `linuxdeploy-x86_64.AppImage` and `linuxdeploy-plugin-qt-x86_64.AppImage` (make sure both are executable), then run:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build -j$(nproc)
DESTDIR=AppDir cmake --install build

export QMAKE=$(which qmake6)
./linuxdeploy-x86_64.AppImage --appdir AppDir --plugin qt --output appimage
```
