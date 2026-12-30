#pragma once

#include <QFrame>

class QWidget;

namespace egtools {

// 常驻「工程纪律」警告条：由主窗口统一挂在所有页面下方，文案只此一份。
// 外观（含警告底色 / 左边框 / 字色）全部由 Theme QSS 按 objectName 提供，
// 组件内不写死任何颜色；水平 Ignored 防止长文案把窗口最小宽度撑大。
QFrame* makeEngineeringNotice(QWidget* parent = nullptr);

} // namespace egtools
