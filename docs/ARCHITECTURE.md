# EGtools 架构与仓库结构

> 内核调用融合层、坐标系约定、源码目录树。总览见根目录 [README.md](../README.md)。

---

## 组件一览

| 组件 | 类型 | 作用 |
| --- | --- | --- |
| **EGpdf2excel** | CLI 内核 | 从 CAD 等轴测 PDF **直接读取可编辑矢量文本**（无 OCR），提取材料表 → CSV / XLSX；支持区域框选提取与页面栅格化渲染。 |
| **EGexcel2df** | CLI 内核 | 对比两份图纸 Excel（旧 vs 新），以 `PIPE NO` 为主键输出变化清单。 |
| **EGpdf2df** | CLI 内核 | 对比两份图纸 PDF（baseline vs target），输出**带红色差异标注**的新 PDF + JSON 摘要。 |
| **EGtools.Core** | 共享库 | 日志转发（`ForwardingWriter`）+ 内嵌内核服务端（`EmbeddedKernel`）+ 文本几何。 |
| **EGtools.Frontend** | Qt 6 应用 | **唯一 GUI**。打开 PDF → 框选/批处理 → 调内核提取与比对 → 预览差异。 |

**引擎一致性**：PDF 解析统一用 [MuPDFCore](https://www.nuget.org/packages/MuPDFCore)（MuPDF 的 .NET 绑定，与 Python / Node / C++ 参考实现同源，中文与多语言文本均正确解析）；图像与差异计算用 [OpenCvSharp4](https://www.nuget.org/packages/OpenCvSharp4)；PDF 写出用 iText7。

---

## 架构与关键约定

### 内核调用融合层

Qt 前端**不直接调 `QProcess`**，而是走一层融合层（`KernelClient`）：

- **内嵌通道（hostfxr）**：把**已发布的同一份**内核 DLL 载入前端进程内调用。优点是无进程启动开销、日志实时回传（内核 stderr 即时转发到界面）。
- **命令行通道（QProcess）**：起 `EGpdf2xxx.exe --json ...` 子进程。
- **`auto`（默认）**：优先内嵌；**仅当内嵌自身失败**才回退命令行，并在界面显示实际走了哪条路。

内嵌通道需要宿主自己的 `*.runtimeconfig.json` 与一份**能服务 framework-dependent 组件**的 hostfxr；工具按候选链（exe 旁 → 机器 .NET 安装，版本降序 → 随包分发目录）**逐个尝试初始化**，取第一个成功者（不同大版本的 hostfxr 能力不同，实测 .NET 10 会拒绝、6.x 可以）。目标机完全没装 .NET 时，内嵌按设计不可用，自动回退命令行。

### 坐标系（重要）

前端、内核、契约**统一**采用与渲染图像一致的约定：

- **左上原点，y 向下增长，单位 = PDF 点（pt）**（与 MuPDF 结构化文本坐标一致）；
- 像素 → 点的唯一映射：**`pt = px / renderScale`**，`renderScale` 由内核 `--render` 下发的 JSON 提供，**不硬编码任何图纸坐标**；
- 区域 bbox 字段为 `x / y / width / height`。

---

## 仓库结构

```text
EGtools/
├── EGtools.Core/                # 共享库：日志转发 + 内嵌内核服务端 + 文本几何
├── EGpdf2excel.Engine/          # PDF 抽取引擎（DLL，MuPDFCore）
│   ├── PdfExtractor.cs          #   主抽取流程（整页表格 → CSV/XLSX）
│   ├── RegionExtractor.cs       #   区域框选提取（动态、零硬编码坐标）
│   ├── RegionContracts.cs       #   区域框选 JSON 契约（请求/响应）
│   ├── PdfRenderer.cs           #   页面栅格化（BMP）
│   ├── ExtractConfig.cs         #   配置加载
│   └── config.json              #   抽取配置（词表/列坐标/页面区间）
├── EGexcel2df.Engine/           # Excel 图纸对比引擎（DLL）
├── EGpdf2df.Engine/             # PDF 图纸差异引擎（DLL，MuPDFCore + OpenCvSharp4 + iText7）
│   ├── DiffEngine.cs            #   配对 + 差异调度
│   ├── TextRedlineDiff.cs       #   文字差异：内容流逐字形重绘（复用原 PDF 字形）
│   ├── PdfVectorDiff.cs         #   矢量差异写出（保留原图矢量 + 矢量标注层）
│   └── config.json              #   差异配置（DPI/阈值/配准/标注）
├── EGpdf2excel/                 # CLI：材料表抽取 / 区域提取 / 页面渲染
├── EGexcel2df/                  # CLI：两份 Excel 对比
├── EGpdf2df/                    # CLI：两份 PDF 差异
├── EGtools.Frontend/            # Qt 6 图形前端（唯一 GUI）
│   ├── src/pdfrender.*          #   PDFium 矢量渲染服务（唯一预览来源）
│   ├── src/pdfview.*            #   页面显示 + 框选 + 坐标映射
│   ├── src/diffpage.*           #   图纸比对页（清单/筛选/跳转）
│   ├── src/materialextractpage.*#   批量提取工作台
│   ├── src/panels.*             #   面板/分割条统一约束（全应用不可拖）
│   ├── src/theme.*              #   设计系统与主题（QPalette + QSS 双轨）
│   ├── src/kernelclient.*       #   内核调用融合层（内嵌 hostfxr + 命令行）
│   ├── packaging/               #   Linux 打包件（.desktop / deb / rpm 控制脚本）
│   ├── tools/                   #   无头探针（kernelclient_test / pdfium_probe）
│   └── build_qt.bat             #   Qt + MSVC + Ninja 单机构建
├── docs/                        # 详细文档（中文 / English / CSDN 文章）—— 由 Windows 安装包分发到 <安装目录>\docs
├── redist/                      # 第三方运行库（gitignore，见 redist/README.md）
├── build_all.ps1                # Windows 一键构建 + 打包（-Arch x64|arm64）
├── build_linux.sh               # Linux 一键构建 + deb/rpm（--arch x64|arm64）
├── verify_in_wsl.sh             # 在 WSL 里真跑 Linux 产物（含真装真跑）
├── build_installer.iss          # Inno Setup 安装包定义
└── LICENSE                      # AGPL-3.0
```

构建产物（`bin/`、`obj/`、`build*/`、`DIST*/`、`installer/`、`.build_trash/`）与临时日志均被 `.gitignore` 排除。
