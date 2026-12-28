#pragma once

#include <QList>
#include <QSettings>
#include <QTranslator>

class Languages {
public:
    struct Choice {
        QString id;
        QString name;
    };

    Languages();
    [[nodiscard]] const QList<Choice>& choices() const { return choices_; }
    [[nodiscard]] const QString& systemLanguageName() const { return system_.name; }
    // An empty preference follows the desktop, even when the current UI is English.
    [[nodiscard]] QString preference() const { return preference_; }
    void select(const QString& id);

private:
    [[nodiscard]] bool supports(const QString& id) const;
    void apply();

    QSettings settings_;
    QList<Choice> choices_;
    Choice system_;
    QString preference_;
    QTranslator qtText_;
    QTranslator gameText_;
};
