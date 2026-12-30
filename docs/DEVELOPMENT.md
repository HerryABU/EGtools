# EGtools 开发、构建与验证

> 面向开发者与 CI：先决条件、Windows / Linux 一键构建、无头自检、环境变量、配置外部化、版本号同步。
> 总览见根目录 [README.md](../README.md)；架构细节见 [ARCHITECTURE.md](ARCHITECTURE.md)；故障排查见 [TROUBLESHOOTING.md](TROUBLESHOOTING.md)。

---

## 构建

### 先决条件

| 项目 | Windows | Linux |
| --- | --- | --- |
| .NET SDK | **9 或 10** | **9+**（无 SDK 时可复用 Windows 侧交叉发布的内核） |
| Qt | **6.11.2 `msvc2022_64`**（arm64 用 `msvc2022_arm64`） | Qt6 **含 `Qt6Pdf`**（Ubuntu 24.04 为 6.4.2） |
| 编译器 | VS 2022 / 2026（「使用 C++ 的桌面开发」）；arm64 交叉需带 `Hostx64\arm64` 工具链的 MSVC + arm64 VC 运行库 | `g++` |
| 构建系统 | Ninja + CMake ≥ 3.21（VS 自带 CMake 亦可） | cmake ≥ 3.21 + ninja 或 make |
| 打包 | Inno Setup 6 | `dpkg-deb`（deb）/ `rpmbuild`（rpm） |
| 其他 | 按 [`redist/README.md`](../redist/README.md) 补齐 `redist/vc143_x64/`（VC++ 运行库，不入库） | — |

### Windows x64（一键）

```powershell
# 首次构建前先按 redist/README.md 放入 VC++ 运行库
.\build_all.ps1                 # 内核 + Qt 前端 + 安装包
.\build_all.ps1 -Clean          # 顺带把 obj/bin 移入 .build_trash 强制全量
```

脚本流程：清理/还原全部项目 → 构建 Core 与三个 Engine DLL → **自包含发布**三个 CLI 到 `DIST\` → 构建 Qt 前端到 `EGtools.Frontend\build` 并部署到 `DIST\EGtoolsFrontend` → 拷 Qt 运行库 / 插件 / VC++ 运行库 → **两级自证** → Inno Setup 出包 → 校验体积。

`build_all.ps1` 会做**逐项自证**，任何一项不过就直接 `throw` 中止（避免打出用旧二进制或缺文件的包）：

1. **依赖闭环**：凡存在于我们 Qt / redist 来源目录里的依赖，都必须出现在发布目录（抓"忘拷某个 Qt 模块"，典型症状 `0xC0000135` 缺 DLL）；
2. **架构一致性**：PE 头逐个读 `e_machine`，全部须等于目标架构（托管程序集的 `IL` 视为合法）；**架构不符且无人导入** ⇒ 剔除，**被导入** ⇒ 硬失败；
3. **真启动发布产物**：真的把 `DIST\EGtoolsFrontend\EGtoolsFrontend.exe` 跑起来（故意不给 PATH 加 Qt 目录，模拟干净机器）并断言 `--version` 含 `Release`；
4. 校验 `CMAKE_BUILD_TYPE` 确为 Release（Ninja 是单配置生成器，必须显式）。

### Windows arm64（交叉编译）

```powershell
.\build_all.ps1 -Arch arm64     # → DIST-arm64\ 与 installer\EGtools-<版本>-arm64.exe
```

- Qt 用 `msvc2022_arm64`（官方 **cross_compiled** 版，**含 Qt6Pdf**）；CMake 走 Qt 的 `qt.toolchain.cmake`；
- 内核加 `-r win-arm64` 并**额外引用** `OpenCvSharp4.runtime.win-arm64`（`OpenCvSharp4.runtime.win` 只有 `win-x64`，不加就"发布成功、一碰 OpenCV 就崩"）；
- arm64 跳过"真启动"自证（本机跑不了），改由架构断言 + 依赖闭环替代，并在结论里明确标注**未真机验证**。

### Linux

```bash
./build_linux.sh                  # 内核 + 前端 + deb + rpm
./build_linux.sh --no-package     # 只构建
./build_linux.sh --kernels-only   # 只出内核（不碰 Qt）
./build_linux.sh --deb            # 只出 deb（同理 --rpm）
./build_linux.sh --no-kernels     # 复用现成内核，只编前端/打包（构建机无需 .NET SDK）
QT_PREFIX=/opt/Qt/6.8.0/gcc_64 ./build_linux.sh   # 指定 Qt

# 交叉发布 arm64 内核（在 x64 上即可）
./build_linux.sh --arch arm64 --kernels-only      # → DIST-linux-arm64/
```

Ubuntu 24.04 依赖：

```bash
sudo apt install dotnet-sdk-9.0 cmake ninja-build g++ qt6-base-dev qt6-pdf-dev dpkg-dev rpm
```

> ⚠️ **Qt 前端不能交叉编译**（需要 aarch64 的 Qt6 + Qt6Pdf）⇒ arm64 的前端与 deb/rpm 必须在 arm64 环境（真机，或 qemu + arm64 chroot）里构建。在 x64 上跑 `--arch arm64` 而不带 `--kernels-only` 会**明确报错退出**，不会静默产出错架构。
>
> ⚠️ `DIST-linux/`（Linux x64）、`DIST-linux-arm64/`、`DIST/`（Windows x64）、`DIST-arm64/` 四个输出目录**刻意分开**——否则同名产物互相覆盖。

### 单独构建

```powershell
# 单个 CLI 内核（自包含）
dotnet publish EGpdf2excel/EGpdf2excel.csproj -c Release -r win-x64 --self-contained true
dotnet publish EGpdf2df/EGpdf2df.csproj       -c Release -r win-x64 --self-contained true

# Qt 前端（cmd / Developer PowerShell）
cd EGtools.Frontend
.\build_qt.bat          # vcvars64 + Ninja + CMake → build\EGtoolsFrontend.exe
```

---

## 自检与验证

本项目把"能不能用"尽量做成**可断言、可复现**的，而不是靠肉眼。前端内置一组无头自检：

| 自检开关 | 验证什么 |
| --- | --- |
| `--test-math` | 坐标映射由渲染倍率与缩放推导，不是硬编码。 |
| `--test-render` | 渲染一页并报告尺寸/格式/平均亮度（"黑页面"诊断）。 |
| `--test-paint` | 渲染后真正画进画布壳，并抓取像素（抓"纯渲染测得出、但实际画布全黑"）。 |
| `--test-ui-paint` | 打开**真实主窗口**加载 PDF，测量画布控件真正显示的像素（在真实嵌套里抓黑画布）。 |
| `--test-vector` | 矢量预览：**按设备分辨率重绘**、比旧位图路径明显更锐、且不黑（首帧即见纸面）。 |
| `--test-continuous` | 连续多页视图：版面 / 命中测试 / 懒渲染（含滚动到末页）。 |
| `--test-batch` | 并发批量提取：线程安全、计数准确、有实际产物。 |
| `--test-theme` | 深浅两套主题**真的**改变渲染亮度（含首页等原先写死颜色的页面）。 |
| `--test-panels` | 面板：宽度预设 / 折叠展开 / 导航面自动交接；并断言**全部 QSplitter 不可拖拽**。 |
| `--test-diffui` | 图纸比对页：清单填充 / 6 种筛选 / 跳转定位。 |
| `--test-update` | 检查更新：语义版本比较 + 真访问 GitHub Releases API（离线只警告不 FAIL）。 |
| `--dump-layout` | 审计窗口布局（最小尺寸、各面板宽度）并退出。 |
| `--selftest` | 端到端：渲染 + 映射 + 提取（走内核融合层）。 |
| `--screenshot` | 真开窗、加载 PDF 并保存窗口/屏幕 PNG（视觉凭证）。 |

### 配套脚本

| 脚本 | 作用 |
| --- | --- |
| `.build_trash/run_regress.ps1` | Windows 全量自检回归（含 **`kernelclient_test`** 与`退出码=0`断言），产出 `PASS/FAIL/SKIP` 汇总。 |
| `verify_in_wsl.sh` | 在 WSL 里**真跑一遍** Linux 产物：环境体检 → 内核真跑 + `ldd` → 前端真编 → 出 deb/rpm 并核对 → **`dpkg -i` 真装真跑** → WSLg 真开窗且断言干净退出。 |
| `EGtools.Frontend/build/kernelclient_test` | 同一份 JSON 请求分别走**内嵌**与**命令行**两条路，比对结果是否一致——"两条路融合"的唯一自动化证据。 |

> ⚠️ 回归必须**断言退出码**，不能只记录：实测过"图存好了、正文全 `[PASS]`，进程却在析构期段错误"（Linux `139` / Windows `0xC0000005`）——只记不判就永远发现不了。

---

## 环境变量

### 图形前端

| 变量 | 作用 |
| --- | --- |
| `EGTOOLS_CLI_DIR` | 指定内核目录（等价于 `--cli-dir`）。 |
| `EGTOOLS_KERNEL_BACKEND` | 内核调用后端：`auto` / `embedded` / `cli`。 |
| `EGTOOLS_THEME` | 强制主题：`light` / `dark`。 |
| `EGTOOLS_LAYOUT` | 强制布局：`sidebar` / `stacked`。 |
| `EGTOOLS_SIDEBAR` / `EGTOOLS_SIDEBAR_WIDTH` | 导航栏折叠状态 / 宽度（180 / 220 / 280）。 |
| `EGTOOLS_RESULTS` | 结果面板折叠状态。 |
| `EGTOOLS_RENDER_BACKEND` | 画布渲染后端：`auto` / `cpu` / `gpu`。 |
| `EGTOOLS_NO_GPU` | 置位即强制 CPU 光栅（"画布黑屏"的一键兜底）。 |
| `EGTOOLS_GL_INJECT_BLACK` | **故障注入**：模拟黑画布，用于验证回退路径真的生效。 |
| `EGTOOLS_GL_LEGACY_PAINT` / `EGTOOLS_GPU_SELFCHECK_OFF` | GL 兼容 / 自检开关（排障用）。 |
| `EGTOOLS_SELFTEST_PDF` | 自检用的 PDF 路径。 |

### 构建 / 验证脚本

| 变量 | 作用 |
| --- | --- |
| `EGTOOLS_ARCH` | `x64` / `arm64`（`build_linux.sh --arch` 的等价形式）。 |
| `EGTOOLS_VERSION` | 覆盖打包版本号。 |
| `EGTOOLS_LINUX_DIST` / `EGTOOLS_LINUX_BUILD` | Linux 产物目录 / 构建目录。 |
| `EGTOOLS_CPACK_STAGE` | CPack 暂存目录（默认放 Linux 原生文件系统，见下）。 |
| `EGTOOLS_MSVC_ENV_READY` | 置位则跳过 MSVC 环境探测（已在 Developer PowerShell 里时用）。 |
| `EGTOOLS_SUDO_PW` | `verify_in_wsl.sh` 里 `dpkg -i` 需要的 sudo 密码（**只从环境读，不落盘**）。 |

---

## 配置外部化

抽取与差异的**全部参数都不写死在代码里**，随产物分发，**改完不需要重新编译**（缺失字段自动合并内置默认值）：

| 文件 | 内容 |
| --- | --- |
| `EGpdf2excel.Engine/config.json` | 抽取词表、列坐标、页面区间、分组小标题规则等。 |
| `EGpdf2df.Engine/config.json` | 差异检测的 DPI、阈值、配准、标注样式等。 |

优先级：`--config` 指定 → 可执行文件同级 `config.json` → 内置默认。

---

## 版本号

| 位置 | 当前值 |
| --- | --- |
| 安装包 / CPack / Linux 包 | **4.4.2** |
| 三个 CLI 内核自报（`EGpdf2excel --version`） | 4.4.2 |
| Qt 前端自报（`EGtoolsFrontend.exe --version`） | 4.4.2 (Release) |

> ✅ 自 4.4.0 起三处版本保持统一（当前 **4.4.2**）：安装包/CPack、.NET 内核程序集、Qt 前端。升级时同步：`build_installer.iss` 的 `MyAppVersion`、`build_all.ps1` 末尾产物名、`build_linux.sh` 的 `EGTOOLS_VERSION`、`EGtools.Frontend/CMakeLists.txt` 的 `CPACK_PACKAGE_VERSION`、各 `.csproj` 的 `Version`/`FileVersion`，以及 `EGtools.Frontend/src` 里的前端版本字符串。
