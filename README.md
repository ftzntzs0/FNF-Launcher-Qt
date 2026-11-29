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

> Note on Arch Linux: if `kimageformats` is installed, `linuxdeploy-plugin-qt` may fail on optional plugins like `kimg_jxr.so` or `kimg_heif.so`. Skip `--plugin qt` and deploy only the needed Qt6 plugins directly with a custom `AppRun`:
>
> ```bash
> rm -rf AppDir
> DESTDIR=AppDir cmake --install build
> mkdir -p AppDir/usr/plugins/{platforms,imageformats,iconengines}
> cp /usr/lib/qt6/plugins/platforms/{libqxcb.so,libqwayland.so} AppDir/usr/plugins/platforms/
> cp /usr/lib/qt6/plugins/imageformats/libq*.so AppDir/usr/plugins/imageformats/
> cp /usr/lib/qt6/plugins/iconengines/libqsvgicon.so AppDir/usr/plugins/iconengines/
>
> cat << 'EOF' > AppRun
> #!/bin/sh
> HERE="$(dirname "$(readlink -f "$0")")"
> export QT_PLUGIN_PATH="$HERE/usr/plugins"
> exec "$HERE/usr/bin/FNFVsliceLauncher" "$@"
> EOF
> chmod +x AppRun
>
> ./linuxdeploy-x86_64.AppImage --appdir AppDir --custom-apprun=AppRun --deploy-deps-only=AppDir/usr/plugins --output appimage
> ```
