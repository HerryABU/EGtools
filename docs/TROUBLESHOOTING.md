# EGtools 故障排查

> 常见现象 → 原因 / 处理。构建与自检见 [DEVELOPMENT.md](DEVELOPMENT.md)，总览见根目录 [README.md](../README.md)。

---

## 故障排查

| 现象 | 原因 / 处理 |
| --- | --- |
| 双击后闪一下黑窗就没了 | 控制台子系统伪装成 GUI 的典型症状 —— 已用 `WIN32_EXECUTABLE TRUE` 规避；若仍出现，从命令行启动看 stderr。 |
| 启动即退出、退出码 `0xC0000135` (`-1073741515`) | 缺 DLL。用 `dumpbin /dependents` 查导入表；构建脚本的"依赖闭环自证"就是抓这个的。 |
| 画布全黑 | 远程桌面 / 虚拟机只给 GDI Generic GL 1.1，而 `QOpenGLWidget` 需要 GL 2.0。置 `EGTOOLS_NO_GPU=1`，或用菜单 **视图 → 渲染后端：CPU 光栅**。默认后端本就是 CPU 光栅，正常不该出现。 |
| 界面显示"内嵌不可用，已回退命令行" | 目标机没装 .NET 运行时（设计内回退，功能不受影响）；若已装仍如此，用 `kernelclient_test` 查各 hostfxr 候选的失败原因。 |
| Linux 上装了包但 `egtools` 不能执行 | exec 位丢失（打包时未保留权限）。用 `ls -l /opt/egtools/EGpdf2excel/EGpdf2excel` 确认是否 `0755`。 |
| Python / 脚本调 `--version` 返回非 0 | 只有 `EGpdf2excel` 支持 `--version`；`EGpdf2df` / `EGexcel2df` 用 `--help` 探活。 |
| 图纸差异报出大量"新增/删除"但肉眼看着一样 | 多半是**页面配对错位**：按真图号（管段号）配对，不要按页码；用 `--vecdiag` / `--vecscan` / `--sheetnos` 排查。 |
| 自比对不为 0 差异 | 说明比对链路有伪差异（常见于连续 `m` 未按子路径组织而造出"幻影线段"）；自比对必须 0 差异是本项目的验收铁律。 |
