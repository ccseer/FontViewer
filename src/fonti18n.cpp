#include "fonti18n.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QTranslator>

namespace fonti18n {

QString hostLanguage()
{
    const auto translators = qApp->findChildren<QTranslator *>();
    for (auto *translator : translators) {
        // The host names its .qm files after the normalized language key
        // ("zh_CN.qm"); fall back to the tag embedded in the .qm itself.
        QString lang = QFileInfo(translator->filePath()).completeBaseName();
        if (lang.isEmpty()) {
            lang = translator->language();
        }
        if (!lang.isEmpty() && !lang.startsWith(QLatin1String("en"),
                                                 Qt::CaseInsensitive)) {
            return lang;
        }
    }
    return {};
}

void installTranslator(QObject *owner)
{
    const QString lang = hostLanguage();
    if (lang.isEmpty()) {
        return;
    }
    auto ptr = new QTranslator(owner);
    if (!ptr->load(QStringLiteral(":/i18n/%1.qm").arg(lang))) {
        delete ptr;
        return;
    }
    QCoreApplication::installTranslator(ptr);
}

}  // namespace fonti18n
