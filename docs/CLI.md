# EGtools CLI 内核参考

> 三个内核均可完全独立运行；stdout 输出 JSON，stderr 输出日志。被前端调用时走同一条契约（内嵌通道通过内存传递，命令行通道落临时文件）。
> 总览见根目录 [README.md](../README.md)。

---

## CLI 内核参考

三个内核都可**完全独立运行**；stdout 输出 JSON，stderr 输出日志。被前端调用时走同一条契约（内嵌通道通过内存传递，命令行通道落临时文件）。

### EGpdf2excel — PDF 材料表抽取 / 区域提取 / 页面渲染

```bash
EGpdf2excel [inputs...] [options]

# 整页表格抽取 → CSV（默认）
EGpdf2excel drawing.pdf
EGpdf2excel "C:/docs/*.pdf" -o out/ -f xlsx
EGpdf2excel -v *.pdf -f both -r ref.xlsx -o out/

# 页面栅格化渲染（输出 BMP + JSON 摘要，供前端显示）
EGpdf2excel --render --page 0 --scale 2 --render-out page0.bmp drawing.pdf

# 区域框选提取（请求 JSON 可来自文件或 stdin）
EGpdf2excel --mode region --json request.json
echo '{...}' | EGpdf2excel --mode region --stdin
```

| 选项 | 说明 |
| --- | --- |
| `inputs` | PDF 文件、目录或通配符；省略时默认当前目录 `*.pdf`。 |
| `-o, --output DIR\|FILE` | 输出目录；单输入时可为单个输出文件（扩展名由 `--format` 决定）。默认与各输入同目录。 |
| `-f, --format csv\|xlsx\|both` | 输出格式（默认 `csv`）。 |
| `-r, --ref FILE.xlsx` | 参考工作簿；用其 `DESCRIPTION` 词表重建无空格 PDF 的描述分词空格。 |
| `--config FILE.json` | 抽取配置（词表 / 列坐标 / 页面区间）；缺省读 exe 同级 `config.json`，再退回内置默认。 |
| `-G, --group-header embed\|omit` | 表内分组小标题（FITTINGS / VALVES / FLANGES…）处理：`embed`（默认，前缀到每条描述）/ `omit`。 |
| `-C, --component merged\|separate` | 组件列布局：`merged`（默认，并入描述，8 列）/ `separate`（独立列，9 列）。 |
| `--tag NAME` | 输出文件名标签（默认 `V3`）→ `<pdf>_<tag>.csv/.xlsx`。 |
| `--render / --page N / --scale S / --render-out F.bmp` | 页面栅格化渲染。 |
| `--mode region / --region / --json / --stdin` | 区域框选提取模式。 |
| `-v, --verbose` | 每页进度与警告输出到 stderr。 |
| `--version` | 显示版本。 |
| `-h, --help` | 显示帮助。 |

**区域提取 JSON 契约**（`RegionRequest`，字段名大小写不敏感）：

```json
{
  "pdf": "C:/docs/drawing.pdf",
  "pages": [0],
  "regions": [
    { "page": 0, "kind": "global_table",       "bbox": {"x":80,"y":60,"width":300,"height":220} },
    { "page": 0, "kind": "material_no_region", "bbox": {"x":40,"y":40,"width":400,"height":60} }
  ],
  "options": { "ocrFallback": true, "mergeOverlapping": true }
}
```

内核返回 `RegionResponse`：每个区域含 `kind`、`ocrUsed`、`pipeNumbers`（编号区）、`table`（表格区的行×列网格）、`words`（区域内全部字框，供叠加 / 调试）。

### EGpdf2df — 两份 PDF 图纸差异

```bash
EGpdf2df baseline.pdf target.pdf -o diff.pdf
EGpdf2df --json request.json        # 或 --stdin
```

| 选项 | 说明 |
| --- | --- |
| `-o, --output F` | 标注 PDF 输出路径。 |
| `-p, --pages L` | 限定比对页；默认 `filter` 语义 = 先按图号全量配对、再筛出指定页。 |
| `--page-mode filter\|pin` | `-p` 的语义：`filter`（默认）/ `pin`（把范围页视为"只比这几页"）。`--pin-pages` 等价于后者。 |
| `--graphic-method vector\|pixel` | 图形差异方法：`vector`（默认，纯矢量检测）/ `pixel`（渲染 + OpenCV 比对）。 |
| `--mark-style semi\|solid\|outline` | 图形标注样式（默认 `semi`：半透明填充 + 彩色描边）。 |
| `--mark-stroke-color #RRGGBB` | 图形标注颜色（默认自动取对比色）。 |
| `--stroke-width PT` / `--stroke-opacity A` | 矢量标注线宽（默认 1.0 pt）/ 不透明度（默认 0.55）。 |
| `--vector-tol PT` | 矢量线段判定容差（默认 3.0 pt）。 |
| `--near-ink-tol PT` | 墨迹重叠容差（默认 0.5 pt）。 |
| `--report-mode cluster\|run` | 图形差异报告方式（默认 `cluster`）。 |
| `--text-added-color` / `--text-removed-color #RRGGBB` | 新增（默认 `#FF0000` 红）/ 删除（默认 `#0000FF` 蓝）文字标注色。 |
| `--text-insert-direction down\|up\|right\|left` | 新增文字的插入方向（默认 `down`）。 |
| `--config FILE` | 差异配置（pdf2df config JSON）。 |
| `--json FILE` / `--stdin` | 从文件 / 标准输入读取 JSON 契约。 |
| `-h, --help` | 显示帮助。 |

**验收口径（本项目自用的铁律）**：同一份 PDF 自己跟自己比，必须 **0 图形差异 / 0 文字差异**；否则说明比对链路引入了伪差异。

### EGexcel2df — 两份 Excel 图纸对比

```bash
EGexcel2df old.xlsx new.xlsx -o changes.xlsx
```

| 选项 | 说明 |
| --- | --- |
| `-o, --output <文件>` | 输出 Excel 路径（默认 `图纸变化清单_<时间戳>.xlsx`）。 |
| `--sheet1 <名称\|序号>` | 旧图纸读取的工作表（默认第 1 个）。 |
| `--sheet2 <名称\|序号>` | 新图纸读取的工作表（默认第 1 个）。 |
| `--json <文件>` / `--locate` | 定位模式：在指定工作表的指定列里查单元格字符串。 |
| `-v, --version` | 显示版本。 |
| `-h, --help` | 显示帮助。 |
