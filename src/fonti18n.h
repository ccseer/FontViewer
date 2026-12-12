#pragma once

#include <QString>

class QObject;

namespace fonti18n {

// Active language of the host application, e.g. "zh_CN". Empty when the host
// runs untranslated (English) or no host translator is installed yet.
QString hostLanguage();

// Installs the plugin translator for the host language once, at viewer
// initialization. The translator is parented to `owner`, not qApp: the host
// sweeps and deletes qApp-owned translators when it updates its own language.
void installTranslator(QObject *owner);

}  // namespace fonti18n
