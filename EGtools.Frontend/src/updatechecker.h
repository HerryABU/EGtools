#pragma once
#include <QObject>
#include <QString>
#include <QNetworkAccessManager>
#include <QNetworkReply>

// 应用版本集中定义（main.cpp 与检查更新共用，避免两处硬编码再次漂移）。
#define EGTOOLS_APP_VERSION "4.4.1"
// GitHub 公开 Release API：取最新版元数据（tag_name / html_url / published_at）。
#define EGTOOLS_RELEASES_API "https://api.github.com/repos/HerryABU/EGtools/releases/latest"
#define EGTOOLS_RELEASES_PAGE "https://github.com/HerryABU/EGtools/releases/latest"

// 检查更新：异步 GET GitHub Releases API，解析 tag_name，做语义版本比较。
// 结果用信号返回，不阻塞 UI；网络失败也通过信号告知（不抛异常、不弹吓人错误）。
class UpdateChecker : public QObject {
    Q_OBJECT
public:
    explicit UpdateChecker(QObject* parent = nullptr);

    // 当前版本（不含构建配置后缀，如 "4.4.0 (Release)" → "4.4.0"）。
    static QString currentVersion();

    // 语义版本比较：a > b 返回 >0，a < b 返回 <0，相等返回 0。
    // 纯字符解析（x.y.z），不用正则；非法段按 0 处理。
    static int compareVersion(const QString& a, const QString& b);

public slots:
    void check();

signals:
    // ok=true 且 newer=true 表示有新版；latest 是远端 tag（如 "4.4.0"）。
    void finished(bool ok, bool newer, const QString& latest, const QString& url, const QString& message);

private slots:
    void onReplyFinished(QNetworkReply* reply);

private:
    QNetworkAccessManager m_net;
    QNetworkReply* m_active = nullptr;
};
