#include "engineeringnotice.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QSizePolicy>
#include <QVBoxLayout>

namespace egtools {

QFrame* makeEngineeringNotice(QWidget* parent)
{
    auto* bar = new QFrame(parent);
    bar->setObjectName(QStringLiteral("engineeringNotice"));
    bar->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);

    auto* row = new QHBoxLayout(bar);
    row->setContentsMargins(12, 7, 12, 7);
    row->setSpacing(10);

    auto* icon = new QLabel(QStringLiteral("⚠"));
    icon->setObjectName(QStringLiteral("engineeringNoticeIcon"));
    icon->setAlignment(Qt::AlignCenter);
    icon->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    row->addWidget(icon);

    auto* textCol = new QVBoxLayout();
    textCol->setContentsMargins(0, 0, 0, 0);
    textCol->setSpacing(2);

    auto* title = new QLabel(QStringLiteral(
        "工程纪律 · 软件跑完，工程师必须自己再检查一遍（行业规范，不能偷懒）"));
    title->setObjectName(QStringLiteral("engineeringNoticeTitle"));
    title->setWordWrap(true);
    title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    textCol->addWidget(title);

    auto* body = new QLabel(QStringLiteral(
        "EGtools 只是工程辅助软件，节省 80%+ 的机械翻图、抄表与复制粘贴时间，不能替你签字。"
        "请回原始图纸逐项核对提取值与差异清单；人工才是最终判别，切勿偷懒依赖机器直接下料、采购或施工。"));
    body->setObjectName(QStringLiteral("engineeringNoticeBody"));
    body->setWordWrap(true);
    body->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    textCol->addWidget(body);

    row->addLayout(textCol, 1);
    return bar;
}

} // namespace egtools
