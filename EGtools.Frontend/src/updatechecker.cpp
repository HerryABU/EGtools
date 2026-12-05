#include "updatechecker.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>
#include <QSslSocket>

namespace {
// 从可能带后缀的版本串里取 "x.y.z" 主版本（"4.4.0 (Release)" → "4.4.0"，
// "v4.4.0" → "4.4.0"）。纯字符扫描，不用正则。
QString normalizeVersion(const QString& s)
{
    QString out;
    bool seenDot = false;
    int dots = 0;
    for (int i = 0; i < s.size(); ++i) {
        const QChar c = s.at(i);
        if (c == QChar('v') && out.isEmpty()) continue;      // 可选 v 前缀
        if (c.isDigit()) { out.append(c); seenDot = false; continue; }
        if (c == QChar('.') && !out.isEmpty() && !seenDot && dots < 2) {
            out.append(c); seenDot = true; ++dots; continue;
        }
        break; // 空格/括号/其他 → 主版本到此为止
    }
    while (out.endsWith(QChar('.'))) out.chop(1);
    return out;
}

// 取 x.y.z 的第 n 段为整数；缺失/非法为 0。
int segment(const QString& v, int n)
{
    int part = 0;
    int cur = 0;
    bool any = false;
    const int len = v.size();
    for (int i = 0; i < len; ++i) {
        const QChar c = v.at(i);
        if (c == QChar('.')) {
            if (cur == n) return any ? part : 0;
            ++cur; part = 0; any = false;
        } else if (c.isDigit()) {
            part = part * 10 + c.digitValue();
            any = true;
        }
    }
    return (cur == n && any) ? part : 0;
}
} // namespace

UpdateChecker::UpdateChecker(QObject* parent) : QObject(parent)
{
    connect(&m_net, &QNetworkAccessManager::finished,
            this, &UpdateChecker::onReplyFinished);
}

QString UpdateChecker::currentVersion()
{
    return normalizeVersion(QStringLiteral(EGTOOLS_APP_VERSION));
}

int UpdateChecker::compareVersion(const QString& a, const QString& b)
{
    const QString va = normalizeVersion(a), vb = normalizeVersion(b);
    for (int i = 0; i < 3; ++i) {
        const int x = segment(va, i), y = segment(vb, i);
        if (x != y) return x > y ? 1 : -1;
    }
    return 0;
}

void UpdateChecker::check()
{
    if (m_active) return; // 防止重复点击发起并发请求
    QNetworkRequest req(QUrl(QStringLiteral(EGTOOLS_RELEASES_API)));
    req.setHeader(QNetworkRequest::UserAgentHeader,
                  QStringLiteral("EGtools/%1 (update-check)").arg(currentVersion()));
    req.setRawHeader("Accept", "application/vnd.github+json");
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);
    // 10 秒超时：网络不通时快速失败，不挂着转圈
    req.setTransferTimeout(10000);

    m_active = m_net.get(req);
    if (!m_active) {
        emit finished(false, false, QString(), QString(),
                      QStringLiteral("无法创建网络请求"));
    }
}

void UpdateChecker::onReplyFinished(QNetworkReply* reply)
{
    if (reply != m_active) return;
    m_active = nullptr;
    const QByteArray body = reply->readAll();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QString err = reply->errorString();
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError || status < 200 || status >= 300) {
        emit finished(false, false, QString(), QString(),
                      QStringLiteral("检查更新失败：%1（HTTP %2）")
                          .arg(err.isEmpty() ? QStringLiteral("网络错误") : err)
                          .arg(status));
        return;
    }

    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(body, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
        emit finished(false, false, QString(), QString(),
                      QStringLiteral("检查更新失败：返回内容不是有效 JSON"));
        return;
    }
    const QJsonObject obj = doc.object();
    const QString latest = obj.value(QStringLiteral("tag_name")).toString();
    const QString url = obj.value(QStringLiteral("html_url")).toString();
    if (latest.isEmpty()) {
        emit finished(false, false, QString(), QString(),
                      QStringLiteral("检查更新失败：Release 元数据缺少 tag_name"));
        return;
    }
    const bool newer = compareVersion(latest, currentVersion()) > 0;
    const QString msg = newer
        ? QStringLiteral("发现新版本 %1（当前 %2）\n是否前往下载？")
            .arg(latest, currentVersion())
        : QStringLiteral("已是最新版本（%1）").arg(currentVersion());
    emit finished(true, newer, latest,
                  url.isEmpty() ? QStringLiteral(EGTOOLS_RELEASES_PAGE) : url, msg);
}
