# 漂移卡丁车 · Drift Kart

**HoloCubic ESP32-S3  ·  v2.7.1  ·  10 条赛道  ·  5 款赛车  ·  中英文界面**

在 320×240 屏幕上进行四车竞速、单人计时，或让自动驾驶带你熟悉赛道。比赛使用 SoftGPU 1.3.2 双核软件渲染，内部画面为 256×192，界面按 320×240 绘制，帧率上限 24 FPS。

[安装文件](package/) · [SoftGPU 开发指南](engine/README.md) · [固件 ABI](firmware/include/module_abi.h) · [English screenshots](docs/Drift-Kart-en.png)

![菜单、车库、赛道选择、驾驶指南、比赛与成绩](docs/Drift-Kart-zh.png)

## 安装与升级

使用支持原生动态模块、PSRAM、手柄服务与 I²S 的 HoloCubic ESP32-S3 固件。将 `package/` 内的文件复制到 SD 卡的应用目录，保留 `modules/` 子目录。刷新应用列表后打开“漂移卡丁车”。

```text
/sd/apps/driftkart/
├── app.info
├── main.lua
├── sfx.pcm
└── modules/
    └── s3kart.so
```

升级时沿用原有应用目录，保留 `garage.dat`，避免生成重复图标或丢失车库选择与最快单圈。四个安装文件共 915,985 字节，已经包含渲染器。无需复制开发用的静态库或头文件。

启动时读取 `/sd/apps/settings.json` 的 `language`，兼容 `locale`、`lang`。中文地区使用简体中文界面，其他语言使用英文。未配置或设置文件不可读时默认中文。更改系统语言后重新打开游戏。

## Quick start

Copy the **contents** of [package](package/) to `/sd/apps/driftkart/` on a compatible HoloCubic ESP32-S3. Keep the `modules` folder intact. Refresh the launcher and open **Drift Kart**. To upgrade, reuse the existing app folder and keep `garage.dat`. The game reads the system language at launch. Choose English in system settings and reopen the game for the English UI.

Use the left stick to steer, A or RT to accelerate, B or LT to brake, X or RB to drift, and Y or LB to boost. START pauses the race. BACK or HOME exits the app.

## 驾驶与操作

| 场景 | 手柄操作 |
|---|---|
| 主菜单 | 上下选择街机竞速、计时挑战、自动驾驶或驾驶指南，A 确认，B 返回上一级 |
| 改装车库 | 左右换车，上下切换 10 种车漆，A 进入选图 |
| 选择赛道 | 左右换图，前三条短赛道默认 2 圈，其他默认 1 圈，X 或上下键在标准圈数和 3 圈之间切换，A 发车 |
| 比赛 | 左摇杆或方向键转向，A 或 RT 油门，B 或 LT 刹车 |
| 漂移与氮气 | 转向时按住 X 或 RB 漂移，氮气达到 30% 且车辆在行进时按 Y 或 LB 使用 |
| 暂停和退出 | START 暂停或继续，可选择重赛或返回首页。手柄 BACK 或 HOME 退出应用 |

街机竞速含三名电脑对手，单人计时没有对手。自动驾驶可看赛道和练习走线，不写入成绩。正式比赛中手柄断开会暂停。启用机身按键时，无手柄比赛自动给油，上下键控制左右，长按转向键漂移，短按 HOME 使用氮气，长按 HOME 退出。

## 开发与验证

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
