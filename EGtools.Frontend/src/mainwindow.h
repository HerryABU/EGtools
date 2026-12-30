#pragma once

#include <QMainWindow>
#include <QString>
#include <QImage>
#include <QVector>
#include <QThreadPool>
#include <QPointer>
#include <functional>
#include <memory>
#include "pdfview.h"
#include "schemes.h"
#include "types.h"

class QComboBox;
class QLabel;
class QTableWidget;
class QTextEdit;
class QListWidget;
class QTreeWidget;
class QTreeWidgetItem;
class QTabWidget;
class QLineEdit;
class QCheckBox;
class QStackedWidget;
class QScrollArea;
class QActionGroup;
class QTabBar;
class QToolButton;
class UpdateChecker;
class QGroupBox;
class QSplitter;
class HomePage;
class SchemePage;
class SchemeStore;
class DiffPage;
class ExcelComparePage;
class CharSegmentPanel;
class MaterialExtractPage;
class PageNavPanel;
class ContinuousPdfView;
class IRegionCanvas;

// The Qt shell. It owns NO PDF processing logic: it displays pages rendered by
// the CLI, captures rubber-band selections, exports the region JSON contract for
// the kernel, invokes the kernels via QProcess, and renders their JSON results.
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(const QString& cliDir = QString(), QWidget* parent = nullptr);

    // Loads a PDF and renders page 0. Returns false (and logs) on failure.
    bool openPdf(const QString& path);

    // ---- 自检钩子（只给无头/自动化测试用，不参与任何业务逻辑）----
    // 端到端画布绘制自检必须能拿到"真实主窗口里那个画布控件"：只有这样才能复现
    // "渲染正常但界面全黑"这类故障（画布控件在 QScrollArea/QStackedWidget 里的
    // 真实处境，与单独 new 一个壳测试并不等价）。
    QWidget* canvasWidgetForTest() const { return m_view.widget; }
    PdfCanvas* canvasForTest() const { return m_view.canvas; }
    bool     canvasIsGpuForTest() const { return m_view.gpu; }
    int      pageCountForTest() const { return m_pageCount; }
    QString  continuousBackendForTest() const { return gpuBackendDescription(); }
    // 切到「PDF 工具」页 —— `onOpen()` 会做这一步（showPage(1)），
    // 自检若只调 openPdf() 而不导航，画布其实处于隐藏页里，抓图只会得到底色。
    void     showPdfPageForTest() { showPage(PagePdf); }
    void     showPageForTest(int index) { showPage(index); }

    // 侧栏状态（自检/布局审计用）：折叠与宽度预设是否真的生效，靠这几个数字核对。
    bool sidebarVisible() const { return m_sidebarVisible; }
    int  sidebarWidthForTest() const { return m_sidebarWidth; }
    bool topNavVisibleForTest() const;   // 定义在 .cpp（QTabBar 此处只是前置声明）
    bool railVisibleForTest() const;     // 同上
    // ⚠️ 用 isHidden() 而不是 isVisible()：结果面板在 QStackedWidget 的非当前页里，
    //    isVisible() 会因为父链被隐藏而恒为 false。isHidden() 只反映控件自身被显式隐藏。
    bool resultsVisibleForTest() const { return m_tabs && !m_tabs->isHidden(); }
    // 侧栏/面板的操作在界面上是私有的（只该由菜单触发），测试用这几个转发入口。
    void setSidebarVisibleForTest(bool v) { setSidebarVisible(v); }
    void setSidebarWidthForTest(int px)   { setSidebarWidth(px); }
    void setResultsVisibleForTest(bool v) { setResultsVisible(v); }
    void setThumbnailsVisibleForTest(bool v) { setThumbnailsVisible(v); }
    void setThumbnailWidthForTest(int px)     { setThumbnailWidth(px); }
    int  thumbWidthForTest() const { return m_thumbWidth; }
    bool thumbVisibleForTest() const { return m_thumbVisible; }

public slots:
    void onOpen();
    void onPrevPage();
    void onNextPage();
    void onRenderPage();
    void onClearRegions();
    void onExportJson();
    void onExtract();
    void onManual();
    void onAbout();
    void onCheckUpdate();
    void onUpdateResult(bool ok, bool newer, const QString& latest,
                        const QString& url, const QString& message);
    void onHome();
    void onWholePageExtract();
    void onSchemes();
    void onCaptureAsScheme();
    void onRewriteRegion(const QString& schemeId, int regionIndex);
    void onReuseScheme(const QString& schemeId);
    void onSchemeStatus(const QString& msg);
    void onModeChanged(int index);
    void onRegionSelected(int page, const QString& kind, const QRectF& rectPt);
    void onTextPreview(int page, const QString& text);
    void onNavItemClicked(QTreeWidgetItem* item, int col);
    void onOcrAlwaysToggled(bool on);

private:
    void buildUi();
    QString cliExe(const QString& name) const;
    void log(const QString& s);
    void setCliDir(const QString& d);
    // 内核调用方式（自动 / 内嵌 / 命令行）—— 融合层的选择，持久化到 QSettings。
    void setKernelBackend(const QString& mode);
    void refreshKernelStatus();
    void showPage(int index);

    // PDFium 把文档加载好之后的收尾（页数 / 各页 pt 尺寸 / 交给各视图）。
    // 打开文档是异步的：这样"打开大图纸"不会卡住界面。
    void onPdfDocumentReady(const QString& path, int pageCount);
    void onPdfOpenFailed(const QString& message);
    // 把 PdfRenderService 的信号接到本窗口（只接一次；两个都是成员函数，
    // 所以可以用 Qt::UniqueConnection —— ⚠️ lambda 配 UniqueConnection 是无效的，
    // Qt 会打印 "unique connections require a pointer to member function" 并**放弃连接**）。
    void wirePdfRenderer();
    // 当前生效的画布（单页精看 或 连续滚动）—— 两者都实现 IRegionCanvas，
    // 于是框选/语义/缩放/叠加层这些操作对视图类型无感。
    IRegionCanvas* activeCanvas() const;
    QScrollArea*   activeScroll() const;
    // 把画布信号接到本窗口（构造与"热换壳"两处都要用，故抽成函数）。
    void wirePdfCanvas();
    // 换画布壳（携带当前页图/缩放/框选/词盒，用户无感）。
    //   wantGpu=false → 一定用光栅；true → 机器可用才用 GPU，否则回落并记日志。
    // 两种触发：GPU 壳首帧画不出内容时自愈（useRasterBackend），
    // 以及用户在「视图 → 渲染后端」里手动切换（setRenderBackend）。
    void rebuildCanvasShell(bool wantGpu, const QString& why);
    void useRasterBackend(const QString& reason);
    // 渲染后端偏好（auto/gpu/raster）：持久化 + 立即重建画布。
    void setRenderBackend(const QString& mode);
    // 切换视图模式：true = 连续滚动（Adobe 式），false = 单页精看。
    void setContinuousMode(bool continuous);
    // 布局模式：false = 侧栏式（导航树在左列）；true = 竖向堆叠式
    // （导航收纳为顶部标签条，缩略图栏下放到底部标签页，画布独占整宽）。
    void setStackedLayout(bool stacked);
    void applyLayoutMode();
    // ---- 侧栏：固定宽度 + 折叠（替代旧版"拖分割条"）----
    void setSidebarVisible(bool visible);
    void setResultsVisible(bool visible);   // 底部结果面板折叠（Ctrl+J）
    void setThumbnailsVisible(bool visible); // 页面缩略图栏折叠（Ctrl+Shift+B）
    void setThumbnailWidth(int px);          // 缩略图栏宽度预设
    void setResultsHeight(int px);           // 结果面板高度预设
    QWidget* makePanelHeader(const QString& title, const char* extraText,
                             std::function<void()> onCollapse, const QString& collapseTip);
    void setSidebarWidth(int px);          // 由预设调用（紧凑/标准/宽）
    void updateNavSurfaces();              // 决定"导航树 / 顶部页签 / 窄导航条"谁显示
    bool stackedLayout() const { return m_stackedLayout; }
    // 主题切换后需要手动刷新的少数几处（画布视口底色等自绘/局部样式）。
    void refreshTheme();
    // 框选是"文档级"的：两个视图各自保存一份，变更时镜像过去 —— 这样切换视图
    // 不会丢框选，导出 JSON / 提取用的也始终是同一份内容。
    void addRegionAll(const Region& r);
    void clearRegionsAll();
    QJsonObject buildRequest() const;
    void refreshJsonPreview();
    void showRegionResponse(const QJsonObject& resp);
    void showRenderSummary(const QString& stdoutJson);

    QVector<RegionSpec> canvasRegions() const;
    void applySchemeToCanvas(const Scheme& s);
    void loadSchemeIntoStore(const Scheme& s);
    // The 9 material-table headers (config-driven); columns 7 & 8 are QTY / WEIGHT.
    static QStringList materialHeaders();

    // Stacked page indices (the left sidebar switches between these).
    enum PageIdx { PageHome = 0, PagePdf = 1, PageDiff = 2, PageExcel = 3, PageScheme = 4,
                   PageMaterials = 5 };
    void navTo(int index);
    // Load every vector word of a page (kernel --words) into the canvas so the
    // rubber band can recognise text live as the user drags.
    void loadPageWords(int page);

    QString m_cliDir;
    QComboBox* m_backendCombo = nullptr;   // 内核调用方式：自动/内嵌(调库)/命令行
    QString m_pdfPath;
    int     m_pageCount = 0;
    int     m_pageIndex = 0;
    double  m_scale = 1.0, m_pwPt = 0, m_phPt = 0;

    PdfViewHost  m_view;      // 画布宿主（GPU 或 CPU 光栅，取决于探测结果）
    QStackedWidget* m_stack = nullptr;
    HomePage*    m_home = nullptr;
    SchemePage*  m_schemes = nullptr;
    SchemeStore* m_schemeStore = nullptr;
    DiffPage*    m_diffPage = nullptr;
    ExcelComparePage* m_excelPage = nullptr;
    MaterialExtractPage* m_materialPage = nullptr;
    PageNavPanel* m_pageNav = nullptr;    // Adobe 风格页面缩略图导航栏
    // 视图：0 = 单页精看（m_view），1 = 连续滚动（m_contView）。
    QStackedWidget*    m_viewStack = nullptr;
    ContinuousPdfView* m_contView  = nullptr;
    QScrollArea*       m_contScroll = nullptr;
    bool               m_continuousMode = false;

    // ---- 布局模式（侧栏式 / 竖向堆叠式）----
    bool       m_stackedLayout = false;
    QTabBar*   m_topNav    = nullptr;   // 顶部导航条（侧栏被折叠 / 堆叠模式下接管导航）
    QWidget*   m_sidePane  = nullptr;   // 侧栏容器（导航树 + 内核设置），**固定宽度**
    QWidget*   m_sideRail  = nullptr;   // 侧栏折叠后留在左边的窄"导航条"（含展开按钮）
    QToolButton* m_railExpandBtn = nullptr;
    QAction*   m_navToggleA = nullptr;   // 视图 → 导航栏（Ctrl+B）
    QAction*   m_resultsToggleA = nullptr; // 视图 → 结果面板（Ctrl+J）
    QSplitter* m_canvasSplit = nullptr; // 缩略图 | 画布（**不可拖动**，见 panels.h）
    QSplitter* m_vertSplit   = nullptr; // 画布 | 结果面板（**不可拖动**）
    QWidget*   m_thumbHost   = nullptr; // 页面缩略图栏（含标题栏与折叠按钮），固定宽度
    QWidget*   m_thumbRail   = nullptr; // 缩略图折叠后留在画布左侧的窄条
    QWidget*   m_resultsHost = nullptr; // 结果面板容器（标题栏 + 标签页），固定高度
    int        m_thumbWidth    = 180;   // 缩略图栏宽度（预设）
    int        m_resultsHeight = 240;   // 结果面板高度（预设）
    bool       m_thumbVisible  = true;
    QAction*   m_thumbToggleA  = nullptr;
    QWidget*   m_kernelBox   = nullptr; // 内核设置（滚动容器；侧栏式在侧栏、堆叠式在底部标签）
    // 侧栏：**固定宽度、不提供拖动改宽**（专业软件用"折叠/切换"而不是推拉）。
    // 宽度由预设决定（紧凑/标准/宽），持久化到 QSettings。
    int        m_sidebarWidth = 220;
    bool       m_sidebarVisible = true;
    void syncTopNav(int page);
    CharSegmentPanel* m_charPanel = nullptr;
    QTreeWidget* m_nav = nullptr;
    QCheckBox*   m_ocrAlwaysCb = nullptr;
    QString      m_rewriteSchemeId;   // non-empty => a rewrite is in progress
    int          m_rewriteRow = -1;
    QComboBox*   m_modeCombo = nullptr;
    QLabel*      m_pageLabel = nullptr;
    QLabel*      m_zoomLabel = nullptr;   // 当前缩放百分比（Ctrl+滚轮 / 适合宽度）
    QScrollArea* m_scroll    = nullptr;   // 画布滚动容器（"适合宽度"需要视口宽度）
    QLabel*      m_recogLabel = nullptr;  // live in-canvas text recognition readout
    QTabWidget*  m_tabs = nullptr;
    QTableWidget* m_table = nullptr;
    QListWidget* m_pipes = nullptr;
    QTextEdit*   m_jsonView = nullptr;
    QTextEdit*   m_logView = nullptr;
    QLineEdit*   m_cliEdit = nullptr;
    // 检查更新（GitHub Releases API）；用 QPointer 防悬垂（checker 是子对象）。
    QPointer<UpdateChecker> m_updateChecker;
};