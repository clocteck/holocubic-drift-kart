# Drift Kart · 漂移卡丁车

[English](#english) · [简体中文](#简体中文)

## English

**Drift Kart · HoloCubic ESP32-S3 · v2.7.1 · 10 tracks · 5 karts · English and Chinese**

Race against three opponents, set a solo lap time, or let Auto Drive show you the racing line. SoftGPU 1.3.2 renders the race at 256×192 in software across both CPU cores. The interface runs at the display’s native 320×240 resolution. The frame rate is capped at 24 FPS.

[Installation files](package/) · [SoftGPU developer guide](engine/README.md) · [Firmware ABI](firmware/include/module_abi.h) · [Chinese screenshots](docs/Drift-Kart-zh.png)

![Drift Kart menus, garage, track selection, controls, race and results](docs/Drift-Kart-en.png)

### Quick start

Use HoloCubic ESP32-S3 firmware with support for native dynamic modules, PSRAM, gamepad services and I²S. Copy the **contents** of [package/](package/) to the SD card as shown below. Keep the modules subfolder intact. Refresh the launcher’s app list and open **Drift Kart**.

```text
/sd/apps/driftkart/
├── app.info
├── main.lua
├── main.png
├── sfx.pcm
└── modules/
    └── s3kart.so
```

**Upgrading** — Reuse the existing app folder to avoid duplicate icons. Keep `garage.dat` to preserve your garage selections and fastest laps. The five installation files total 953,773 bytes and include the renderer. You can leave the development libraries and headers on your computer.

**Language** — At launch, the game reads `language` from `/sd/apps/settings.json`. It also accepts `locale` and `lang`. Chinese locales use Simplified Chinese. All other locales use English. If the setting is missing or the file is unreadable, the game defaults to Chinese. Reopen the game after changing the system language.

### Driving and controls

| Screen or action | Gamepad controls |
|---|---|
| Main menu | Press Up or Down to choose Arcade, Time Trial, Auto Drive or Controls. Press A to confirm or B to go back. |
| Garage | Press Left or Right to switch karts and Up or Down to cycle through 10 paint colors. Press A to choose a track. |
| Track selection | Press Left or Right to change tracks. The first three short tracks default to two laps, the rest to one. Press X, Up or Down to switch between the default and three laps. Press A to start. |
| Racing | Steer with the left stick or D-pad. Accelerate with A or RT and brake with B or LT. |
| Drifting and boost | Hold X or RB while steering to drift. Press Y or LB while moving with at least 30% nitro to boost. |
| Pause and exit | Press START to pause or resume. The pause menu lets you restart or return to the main menu. Press BACK or HOME on the gamepad to exit the app. |

**Arcade** pits you against three computer-controlled karts. **Time Trial** gives you the track to yourself. **Auto Drive** lets you study the racing line without recording a result. If the gamepad disconnects during a competitive race, the game pauses.

With the device buttons enabled and no gamepad connected, the kart accelerates automatically. Use Up to steer left and Down to steer right. Hold either direction to drift. Tap HOME to boost or hold HOME to exit.

### Development and verification

The [SoftGPU developer guide](engine/README.md) covers library selection, memory budgets, rendering your first frame, dynamic meshes, dual-core scheduling, troubleshooting and static library checksums.

Use PowerShell 7 and Xtensa ESP GCC 14.2.0. Run the following command from the repository root to build the release module at `build/release/s3kart.so`.

```powershell
./build.ps1 -OutputDir ./build/release
```

| Path | Contents |
|---|---|
| [src](src/) | Karts, tracks, physics, UI, sound effects and host integration |
| [engine](engine/) | Standard and tiled SoftGPU 1.3.2 release libraries, matching headers and documentation. Engine implementation sources are excluded. |
| [firmware/include](firmware/include/) | Module ABI and supporting headers from commit `6d29cf71` on the firmware’s `develop` branch |
| [tools](tools/) | Glyph and sound generators, plus the RGB565 desktop previewer |
| [tests](tests/) | Regression tests for driving, collisions, scenes and display output |

The bundled libraries and headers suffice for device builds. Desktop tests also require Zig and SoftGPU source code that compiles for the host CPU. Run `./tests/run.ps1 -EngineRoot <engine-directory>` to specify its location. Desktop builds cannot link against the Xtensa static libraries.

The game ships with generated glyphs and sound effects. After editing UI text, run `python tools/labels.py` with Pillow and the Noto Sans SC variable font. Set `S3KART_FONT` to specify the font file. After changing mechanical sounds, run `python tools/bake_sfx.py --report` with NumPy to update the audio file and matching declarations together.

For v2.7.1, desktop preview checks covered 42 scenes per language, including every track, controller disconnects, wrong-way warnings and finish-line transitions. The checks compared full-frame rendering with LCD strip rendering pixel by pixel. The screenshots come from the desktop renderer. Device frame rates vary with the scene and system load.

---

## 简体中文

**HoloCubic ESP32-S3  ·  v2.7.1  ·  10 条赛道  ·  5 款赛车  ·  中英文界面**

在 320×240 屏幕上进行四车竞速、单人计时，或让自动驾驶带你熟悉赛道。比赛使用 SoftGPU 1.3.2 双核软件渲染，内部画面为 256×192，界面按 320×240 绘制，帧率上限 24 FPS。

[安装文件](package/) · [SoftGPU 开发指南](engine/README.md) · [固件 ABI](firmware/include/module_abi.h) · [English screenshots](docs/Drift-Kart-en.png)

![菜单、车库、赛道选择、驾驶指南、比赛与成绩](docs/Drift-Kart-zh.png)

### 安装与升级

使用支持原生动态模块、PSRAM、手柄服务与 I²S 的 HoloCubic ESP32-S3 固件。将 `package/` 内的文件复制到 SD 卡的应用目录，保留 `modules/` 子目录。刷新应用列表后打开“漂移卡丁车”。

```text
/sd/apps/driftkart/
├── app.info
├── main.lua
├── main.png
├── sfx.pcm
└── modules/
    └── s3kart.so
```

升级时沿用原有应用目录，保留 `garage.dat`，避免生成重复图标或丢失车库选择与最快单圈。五个安装文件共 953,773 字节，已经包含渲染器。无需复制开发用的静态库或头文件。

启动时读取 `/sd/apps/settings.json` 的 `language`，兼容 `locale`、`lang`。中文地区使用简体中文界面，其他语言使用英文。未配置或设置文件不可读时默认中文。更改系统语言后重新打开游戏。

### 驾驶与操作

| 场景 | 手柄操作 |
|---|---|
| 主菜单 | 上下选择街机竞速、计时挑战、自动驾驶或驾驶指南，A 确认，B 返回上一级 |
| 改装车库 | 左右换车，上下切换 10 种车漆，A 进入选图 |
| 选择赛道 | 左右换图，前三条短赛道默认 2 圈，其他默认 1 圈，X 或上下键在标准圈数和 3 圈之间切换，A 发车 |
| 比赛 | 左摇杆或方向键转向，A 或 RT 油门，B 或 LT 刹车 |
| 漂移与氮气 | 转向时按住 X 或 RB 漂移，氮气达到 30% 且车辆在行进时按 Y 或 LB 使用 |
| 暂停和退出 | START 暂停或继续，可选择重赛或返回首页。手柄 BACK 或 HOME 退出应用 |

街机竞速含三名电脑对手，单人计时没有对手。自动驾驶可看赛道和练习走线，不写入成绩。正式比赛中手柄断开会暂停。启用机身按键时，无手柄比赛自动给油，上下键控制左右，长按转向键漂移，短按 HOME 使用氮气，长按 HOME 退出。

### 开发与验证

[SoftGPU 开发指南](engine/README.md) 包含库选择、内存预算、首帧示例、动态网格、双核调度、故障定位和静态库校验值。

使用 PowerShell 7 和 Xtensa ESP GCC 14.2.0。在仓库根目录执行以下命令生成正式模块，产物位于 `build/release/s3kart.so`。

```powershell
./build.ps1 -OutputDir ./build/release
```

| 路径 | 内容 |
|---|---|
| [src](src/) | 赛车、赛道、物理、界面、音效与宿主适配代码 |
| [engine](engine/) | SoftGPU 1.3.2 标准与分块正式库、匹配头文件和说明，不含引擎实现源文件 |
| [firmware/include](firmware/include/) | 固件 develop 提交 `6d29cf71` 的模块 ABI 与依赖头文件 |
| [tools](tools/) | 字形、音效生成工具和 RGB565 桌面预览程序 |
| [tests](tests/) | 驾驶、碰撞、场景与显示回归测试 |

设备模块可使用本仓库自带的库和头文件构建。桌面测试另需 Zig 和可在宿主 CPU 上编译的 SoftGPU 源码，通过 `./tests/run.ps1 -EngineRoot <引擎目录>` 指定。Xtensa 静态库不能用于桌面链接。

游戏已附带生成好的字形和音效。修改界面文字时，使用 Python、Pillow 和 Noto Sans SC 可变字体运行 `python tools/labels.py`，可通过 `S3KART_FONT` 指定字体文件。修改机械音效时，用 Python 和 NumPy 运行 `python tools/bake_sfx.py --report`，同步更新音效文件和对应声明。

2.7.1 的中英文桌面预览分别检查了 42 个场景，包括全部赛道、断连、逆行与冲线过渡。预览采用整帧与 LCD 分条绘制的逐像素对比。截图来自桌面渲染，实际设备帧率取决于场景及系统负载。

[Back to English](#english)
