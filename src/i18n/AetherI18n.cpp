#include "AetherI18n.h"
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QTranslator>

namespace AetherI18n {
namespace { QTranslator translator; }

bool load(QApplication& app, const QString& language)
{
    app.removeTranslator(&translator);
    const QString file = QCoreApplication::applicationDirPath() +
                         "/i18n/aether_" + language + ".qm";
    if (!translator.load(file)) return false;
    app.installTranslator(&translator);
    return true;
}

QString text(const QString& source)
{
    const QByteArray utf8 = source.toUtf8();
    return QCoreApplication::translate("Aether", utf8.constData());
}
}
