#pragma once

#include "gui/theme.h"
#include "theme_file.h"
#include <QHash>
#include <QList>
#include <QString>
#include <expected>

class Themes {
public:
    Themes();
    // Discover external themes on demand. The built-in theme is always available.
    [[nodiscard]] QList<ThemeError> refresh();
    [[nodiscard]] const QList<ThemeInfo>& choices() const { return choices_; }
    [[nodiscard]] std::expected<Theme, ThemeError> load(const QString& id) const;

private:
    QList<ThemeInfo> choices_;
    QHash<QString, QString> paths_;
};
