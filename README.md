# 深渊幸存者 · C++ 版 (Abyss Survivor)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

从浏览器小游戏完整移植到原生 C++ 桌面版，使用 **SFML 2.6** 渲染与音频。
无 JavaScript、无浏览器、无 Electron，编译后是单个原生可执行文件。

> GitHub 仓库：https://github.com/gongwenxuan2007/abyss-survivor-cpp

## 功能

与 HTML 原版一致：

- **10 种普通怪 + 6 个守关 BOSS**（每 50 关轮换，各有专属技能）
- **7 种武器**（飞剑 / 回旋镖 / 追踪弩 / 冰霜 / 榴弹 / 连锁闪电 / 烈焰），自动攻击
- **16 种技能**，升级三选一
- **真正可进入的房屋**：四面墙 + 南侧门洞，走进去屋顶变透明，可见屋内家具与物资
- **地面物资拾取**：5 类物资，走近自动吸附；木箱 / 宝箱 / 书架按 `E` 搜刮
- 草地 / 水塘 / 树木 / 岩石 / 遗迹石柱 / 木箱等地形与障碍
- 粒子特效、飘字、屏幕震动、程序化音效（无外部音频文件）
- 3600×3600 大地图 + 小地图

## 操作

| 按键 | 功能 |
|------|------|
| `WASD` / 方向键 | 移动 |
| `E` | 开箱 / 搜刮家具 |
| `1` `2` `3` | 升级时选择卡片 |
| `M` | 静音切换 |
| `ESC` | 暂停 / 继续 |
| `空格` | 开始 / 重新开始 |

## 编译

### 快速开始（Windows）

1. 克隆仓库：
   ```bat
   git clone https://github.com/gongwenxuan2007/abyss-survivor-cpp.git
   cd abyss-survivor-cpp
   ```
2. 获取 SFML 2.6.2：下载 [SFML-2.6.2-windows-gcc-13.1.0-mingw-64-bit.zip](https://www.sfml-dev.org/files/SFML-2.6.2-windows-gcc-13.1.0-mingw-64-bit.zip)，
   解压到项目目录，形成 `SFML-2.6.2/include`、`SFML-2.6.2/lib`、`SFML-2.6.2/bin`。
3. 安装 MSYS2 UCRT64 工具链：
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc
   ```
4. 双击 `build.bat` 编译，运行 `build\AbyssSurvivor.exe`。

> 注：仓库不含 SFML 预编译库与编译产物（`.gitignore` 已排除），请按上述步骤获取。
> 若你在本机原有环境中已附带这些文件，可直接双击 `build\AbyssSurvivor.exe` 运行。

### 依赖（其他环境）

- C++17 编译器（GCC / Clang / MSVC）
- SFML 2.5+（graphics / window / audio / system）

### Windows (MSYS2 / MinGW-w64)

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc
# 用 build.bat 或：
g++ -std=c++17 -O2 -Iinclude -ISFML-2.6.2/include src/*.cpp \
    -LSFML-2.6.2/lib -o build/AbyssSurvivor.exe \
    -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system
```

### Linux (Debian / Ubuntu)

```bash
sudo apt install libsfml-dev cmake g++
mkdir build && cd build
cmake .. && make -j4
./AbyssSurvivor
```

### macOS (Homebrew)

```bash
brew install sfml cmake
mkdir build && cd build
cmake .. && make -j4
./AbyssSurvivor
```

### Visual Studio

```bat
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
build\Release\AbyssSurvivor.exe
```

## 部署

SFML 是动态链接的，分发时需要带上对应的 DLL：

- **Windows (MinGW)**：从 `C:\msys64\mingw64\bin\` 复制
  `sfml-graphics-2.dll`、`sfml-window-2.dll`、`sfml-audio-2.dll`、
  `sfml-system-2.dll`、`openal32.dll`、`libgcc_s_seh-1.dll`、
  `libstdc++-6.dll`、`libwinpthread-1.dll` 到 exe 同目录。

## 项目结构

```
abyss-survivor-cpp/
├── CMakeLists.txt
├── include/game.hpp       所有类型与游戏类声明
├── src/
│   ├── main.cpp           入口、窗口、事件、主循环
│   ├── data.cpp           技能/武器/敌人配置表
│   ├── world.cpp          世界生成、碰撞、地形缓存
│   ├── logic.cpp          游戏逻辑（生成/战斗/升级/更新）
│   ├── render.cpp         全部绘制（房屋/怪物/HUD/界面）
│   └── audio.cpp          程序化音效生成
├── build.bat              Windows 一键编译脚本
├── CMakeLists.txt         跨平台构建
├── LICENSE                MIT 许可
└── README.md
```

## 许可

MIT License，详见 [LICENSE](LICENSE)。SFML 遵循其自身许可（zlib/png）。
