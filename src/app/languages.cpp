#include "languages.h"
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <algorithm>

namespace {
const QString directory = QStringLiteral(":/i18n");
const QString prefix = QStringLiteral("minesweeper_");
const QString preferenceKey = QStringLiteral("ui/language");

QString catalogId(const QString& path) {
    return QFileInfo(path).completeBaseName().mid(prefix.size());
}

QString systemLanguageId() {
    QTranslator translator;
    const auto load = [&](const QLocale& locale) {
        return translator.load(locale, QStringLiteral("minesweeper"), QStringLiteral("_"),
                               directory);
    };
    const auto languages = QLocale::system().uiLanguages();
    for (const auto& tag : languages) {
        const QLocale locale(tag);
        if (locale.language() == QLocale::English || locale.language() == QLocale::C)
            break;
        // Match the same script in another region, e.g. zh_HK → zh_TW.
        const QLocale sameScript(locale.language(), locale.script());
        if (load(locale) || (locale != sameScript && load(sameScript)))
            return catalogId(translator.filePath());
    }
    return QStringLiteral("en");
}
} // namespace

Languages::Languages() : settings_(QStringLiteral("Minesweeper"), QStringLiteral("minesweeper")) {
    //: The name of your language in its own script, as shown in the language menu.
    constexpr auto nativeName = QT_TRANSLATE_NOOP("LanguageMenu", "English");
    choices_.append({QStringLiteral("en"), QString::fromLatin1(nativeName)});
    system_ = choices_.constFirst();
    const auto systemId = systemLanguageId();

    const QDir resources(directory);
    const auto files = resources.entryList({prefix + "*.qm"}, QDir::Files, QDir::Name);
    for (const auto& file : files) {
        const auto id = catalogId(file);
        QTranslator catalog;
        if (id.isEmpty() || supports(id) || !catalog.load(resources.filePath(file)))
            continue;
        QString label = catalog.translate("LanguageMenu", nativeName);
        if (label.isEmpty())
            label = QLocale(id).nativeLanguageName();
        choices_.append({id, label.isEmpty() ? id : label});
        if (id == systemId)
            system_ = choices_.constLast();
    }

    const QString saved = settings_.value(preferenceKey).toString();
    if (supports(saved))
        preference_ = saved;
    apply();
}

bool Languages::supports(const QString& id) const {
    return std::ranges::find(choices_, id, &Choice::id) != choices_.end();
}

void Languages::select(const QString& id) {
    if (id == preference_ || (!id.isEmpty() && !supports(id)))
        return;
    preference_ = id;
    apply();
    if (id.isEmpty())
        settings_.remove(preferenceKey);
    else
        settings_.setValue(preferenceKey, id);
    settings_.sync();
}

void Languages::apply() {
    QCoreApplication::removeTranslator(&gameText_);
    QCoreApplication::removeTranslator(&qtText_);
    const auto& id = preference_.isEmpty() ? system_.id : preference_;
    if (id != "en" && gameText_.load(directory + "/" + prefix + id + ".qm")) {
        if (qtText_.load(QLocale(gameText_.language()), QStringLiteral("qtbase"),
                         QStringLiteral("_"), QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
            QCoreApplication::installTranslator(&qtText_);
        QCoreApplication::installTranslator(&gameText_);
    }
    QGuiApplication::setApplicationDisplayName(
        QCoreApplication::translate("Application", "Minesweeper"));
}
