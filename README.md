# EGtools

**工程图纸材料表提取与对比工具集** · A toolkit for extracting and comparing engineering drawing material tables

[![License: AGPL v3](https://img.shields.io/badge/License-AGPL_v3-blue.svg)](LICENSE)
[![CI](https://github.com/HerryABU/EGtools/actions/workflows/ci.yml/badge.svg)](https://github.com/HerryABU/EGtools/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/HerryABU/EGtools)](https://github.com/HerryABU/EGtools/releases/latest)
![Platform: Windows x64 / arm64](https://img.shields.io/badge/Platform-Windows%20x64%20%7C%20arm64-0078D4)
![Platform: Linux x64 / arm64](https://img.shields.io/badge/Platform-Linux%20x64%20%7C%20arm64-FCC624)

EGtools 面向 **CAD 等轴测（isometric）PDF 图纸**与**管道材料表（Excel）**，把"人工翻图、抄表、逐个比对版本"变成一条可复现的流水线。**Qt 图形前端只做壳**，全部 PDF / Excel 处理下沉到**三个独立 .NET CLI 内核**，通过 JSON / 文件契约解耦 —— 内核既能被界面驱动，也能在脚本、CI、批处理里单独使用。

```text
        ┌─────────────────────────────┐        ┌──────────────────────────────┐
        │  EGtools.Frontend  (Qt 6)   │        │   三个 .NET CLI 内核（独立可用） │
        │  ─────────────────────────  │        │  ──────────────────────────  │
        │  画布 / 框选 / 差异清单      │  契约  │  EGpdf2excel  PDF → 材料表      │
        │  面板 / 主题 / 方案          │ ─────► │  EGexcel2df   Excel 版本对比    │
        │  PDFium 矢量预览             │ JSON   │  EGpdf2df     PDF 图纸差异      │
        └─────────────────────────────┘        └──────────────────────────────┘
                  内核调用融合层：① 内嵌调库（hostfxr）② 命令行（QProcess）
```

---

## 为什么选 EGtools？

| 对比 | 传统人工 / 通用工具 | EGtools |
| --- | --- | --- |
| 材料表 | 手抄或 OCR，易错、空格丢失 | **直接读可编辑矢量字形**，精确到字符；纯字符状态机识别管线号 |
| 列定位 | 硬编码坐标，换版式就失效 | **由字形几何涌现**（y 聚类 + 墨盒间隙分列），不硬编码列坐标 |
| 图纸差异 | 像素 diff，缩放/重打印误报爆炸 | **纯矢量共线覆盖匹配 + 几何标定**，按真图号配对，三态标注 |
| 文字标注 | 依赖系统字体，中文/土耳其语乱码 | **内容流逐字形重绘**，复用原 PDF 自带字形，零系统字体依赖 |
| 使用形态 | 单一 GUI 或单一脚本 | GUI + 三个可独立运行的 CLI + 内嵌/命令行双通道 |

---

## 特性

> 下面按模块列出**能力名**；每项机制、参数与边界条件见 [docs/FEATURES.md](docs/FEATURES.md)。

### 材料表提取（EGpdf2excel）
- 矢量文本直取，无 OCR（仅区域确无矢量文字时兜底并标记 `ocrUsed`）
- 表格分列由字形几何涌现、空格重建（支持参考工作簿词表校准）
- 管线号纯字符状态机，原样返回不剥离后缀
- 区域框选提取（全域表 / 细表 / 材料编号区）+ 图中管线号↔材料表一一对应核对
- 批量并发；输出 CSV / XLSX / 两者，组件列可合并或独立

### 图纸差异（EGpdf2df）
- 图形与文字两路独立：图形纯矢量检测（几何标定 + 共线覆盖匹配），文字内容流逐字形重绘
- 按真图号（管段号）配对，无图号页用线画指纹兜底
- 三态标注：删除 / 新增 / 变更
- 输出保留原图矢量的标注 PDF + JSON 摘要；阈值、颜色、样式全可配

### Excel 版本对比（EGexcel2df）
- 以 `PIPE NO` 分组、`TABLE + DN(mm) + DESCRIPTION + NO` 为项目唯一键
- 输出整条 PIPE 与项目的增/删及 `QTY` 变化，多工作表 Excel

### 图形前端（EGtools.Frontend）
- PDFium 矢量预览（CPU 光栅 + 异步分块 + 缓存 + 渐进细化；GL 不足自动回退）
- 框选方案具名复用、双布局、三面板折叠、深浅主题、差异清单点击跳转
- 检查更新（帮助 → 检查更新，访问 GitHub Releases API）

---

## 平台支持

| 平台 | 形态 | 状态 |
| --- | --- | --- |
| **Windows 10 1809+ / 11（x64）** | `installer\EGtools-<版本>-x64.exe`（Inno Setup），或免安装复制 `DIST\` | ✅ 本机构建 + 全量自检回归 |
| **Windows on ARM（arm64）** | `installer\EGtools-<版本>-arm64.exe`；在 x64 上**交叉编译**产出 | ⚠️ 已产出并通过架构/依赖自证；**未在 arm64 真机上运行过** |
| **Linux x64** | `deb` / `rpm`（装到 `/opt/egtools`，软链 `/usr/bin/egtools`） | ✅ 在 WSL2 真装真跑通过 |
| **Linux arm64** | 内核可交叉发布；**deb/rpm 需在 arm64 环境里打** | ⚠️ 内核已在 qemu + arm64 chroot 真跑通过；arm64 安装包未产出 |

> Windows x64 ↔ arm64 模拟是**单向的**（只有 arm64 能跑 x64），故 arm64 产物用架构断言 + 依赖闭环替代真启动，构建结论会明确标注"未真机验证"。

---

## 快速开始

**Windows**：下载 [最新 Release](https://github.com/HerryABU/EGtools/releases/latest) 的 `EGtools-<版本>-x64.exe` 安装，或解压 `DIST\` 直接运行 `EGtoolsFrontend\EGtoolsFrontend.exe`。

- 安装包默认装到 `Program Files\EGtools`，建开始菜单项与桌面快捷方式，随附文档装到 `<安装目录>\docs`；卸载走「应用和功能」或 `unins000.exe`。
- 安装包按架构分开：**arm64 包在 x64 机器上会被直接拒绝安装**，反之亦然，不会装错。
- 免安装 `DIST\` 已含自包含 .NET 9 内核 + Qt / VC++ 运行库 ⇒ **目标机无需安装 .NET、Qt 或 VC++ 运行库**。

**Linux**：
```bash
sudo dpkg -i egtools-<版本>-Linux.deb     # Debian / Ubuntu
sudo rpm  -i egtools-<版本>-Linux.rpm     # Fedora / RHEL
```
装到 `/opt/egtools` 并建 `/usr/bin/egtools` 软链；依赖按本发行版实测反推（Qt6 + OpenCV 系统库 + `libicu` / `libssl`）；卸载 `sudo dpkg -r egtools` 或 `sudo rpm -e egtools`。

更多安装与验证细节见 [docs/README_zh.md](docs/README_zh.md) / [docs/README_en.md](docs/README_en.md)。

> ⚠️ 探活注意：**只有 `EGpdf2excel` 支持 `--version`**；`EGpdf2df` 与 `EGexcel2df` 回 `Unknown option`（退出码 2），脚本里请用 `--help`。

---

## 文档导航

| 想知道 | 去哪看 |
| --- | --- |
| 每项功能的机制、界面导航、快捷键、框选语义 | [docs/FEATURES.md](docs/FEATURES.md) |
| 三个 CLI 的全部命令、选项、JSON 契约、验收口径 | [docs/CLI.md](docs/CLI.md) |
| 构建 / 打包 / 自检 / 环境变量 / 配置外部化 / 版本号 | [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) |
| 内核调用融合层、坐标系、源码目录树 | [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) |
| 常见现象的原因与处理 | [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md) |
| 终端用户使用说明书（中文 / English，随安装包分发） | [docs/README_zh.md](docs/README_zh.md) · [docs/README_en.md](docs/README_en.md) |
| 实现细节技术文章（CSDN 风格） | [docs/CSDN_等轴测PDF材料表提取与对比.md](docs/CSDN_等轴测PDF材料表提取与对比.md) |

---

## 顶层结构

```text
EGtools/
├── EGtools.Core/                # 共享库：日志转发 + 内嵌内核服务端 + 文本几何
├── EGpdf2excel.Engine/          # PDF 抽取引擎（DLL，MuPDFCore）
├── EGexcel2df.Engine/           # Excel 图纸对比引擎（DLL）
├── EGpdf2df.Engine/             # PDF 图纸差异引擎（DLL，MuPDFCore + OpenCvSharp4 + iText7）
├── EGpdf2excel|EGexcel2df|EGpdf2df/   # 三个自包含 CLI 内核
├── EGtools.Frontend/            # Qt 6 图形前端（唯一 GUI）
├── docs/                        # 详细文档（随 Windows 安装包分发到 <安装目录>\docs）
├── redist/                      # 第三方运行库（gitignore，见 redist/README.md）
├── build_all.ps1                # Windows 一键构建 + 打包（-Arch x64|arm64）
├── build_linux.sh               # Linux 一键构建 + deb/rpm（--arch x64|arm64）
├── verify_in_wsl.sh             # WSL 真跑 Linux 产物（含真装真跑）
├── build_installer.iss          # Inno Setup 安装包定义
└── LICENSE                      # AGPL-3.0
```

完整目录树见 [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)。

---

## 许可证

本项目以 **GNU Affero General Public License v3.0 (AGPL-3.0)** 开源，详见 [LICENSE](LICENSE)。版权 © 2026 HerryABU。

> AGPL-3.0 是强 copyleft：如果把本工具作为网络服务提供给别人使用，也需要向使用者提供对应源码。
