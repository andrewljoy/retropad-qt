# RetroPad Qt

A simple, lightweight text editor for Linux, inspired by [RetroPad](https://github.com/PlummersSoftwareLLC/retropad). Built with Qt6 and CMake.

## Features
- Word wrap toggle (hides status bar when on)
- Find/replace/go-to-line
- Font selection
- Time/date insert (F5)
- Drag-and-drop file open
- UTF-8/UTF-16 BOM-aware I/O
- Classic Notepad menus/shortcuts

## Build on Fedora (Qt6)
```
sudo dnf install cmake qt6-qtbase-devel qt6-qttools-devel gcc-c++
mkdir build && cd build
cmake ..
make -j$(nproc)
./RetroPadQt
```

## License
GPL v3
