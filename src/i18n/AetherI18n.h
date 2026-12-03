#pragma once
#include <QString>
class QApplication;

namespace AetherI18n {
bool load(QApplication& app, const QString& language);
QString text(const QString& source);
}
