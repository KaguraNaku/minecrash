#include "theme.h"

QString Theme::styleSheet() const {
    QString sheet = QStringLiteral(R"(
    QWidget {
        color: %1;
        font-size: 14px;
    }
    QWidget#window, QDialog { background: %2; }
    QLabel#title { font-size: 23px; font-weight: 800; }
    QLabel#dimensions { color: %3; font-size: 12px; }
    QFrame#levels, QFrame#panel {
        background: %4;
        border: 1px solid %5;
        border-radius: 12px;
    }
    QFrame#panel { border-radius: 18px; }
    QScrollArea, QScrollArea > QWidget > QWidget {
        border: none;
        background: transparent;
    }
    QScrollArea::corner { background: %4; }
    )")
                        .arg(window.text.name(), window.background.name(), window.dimensions.name(),
                             window.panel.name(), window.panelBorder.name());
    sheet += QStringLiteral(R"(
    QScrollBar { background: %1; border: none; border-radius: 5px; }
    QScrollBar:vertical { width: 10px; }
    QScrollBar:horizontal { height: 10px; }
    QScrollBar::handle { background: %2; border-radius: 5px; }
    QScrollBar::handle:vertical { min-height: 30px; }
    QScrollBar::handle:horizontal { min-width: 30px; }
    QScrollBar::handle:hover { background: %3; }
    QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; }
    QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
    )")
                 .arg(window.scrollTrack.name(), window.scrollHandle.name(),
                      window.scrollHandleHover.name());
    sheet += QStringLiteral(R"(
    QPushButton {
        background: %1;
        color: %2;
        border: 1px solid transparent;
        border-radius: 8px;
        padding: 6px 12px;
        font-weight: 600;
    }
    QPushButton#level { background: transparent; padding: 5px 10px; }
    QPushButton#step { padding: 0; font-size: 18px; }
    QPushButton#help, QPushButton#language, QPushButton#theme {
        border-radius: 17px; padding: 0; font-size: 18px;
    }
    QPushButton#language::menu-indicator, QPushButton#theme::menu-indicator {
        image: none; width: 0; height: 0;
    }
    )")
                 .arg(window.button.name(), window.buttonText.name());
    sheet += QStringLiteral(R"(
    QMenu { background: %1; border: 1px solid %2; padding: 5px; }
    QMenu::item { padding: 8px 22px 8px 32px; border-radius: 6px; }
    QMenu::item:selected { background: %3; }
    QMenu::item:checked { color: %4; font-weight: bold; }
    QMenu::item:disabled { color: %5; }
    QMenu::separator { height: 1px; background: %2; margin: 4px 8px; }
    )")
                 .arg(window.panel.name(), window.border.name(), window.hover.name(), accent.name(),
                      window.dimensions.name());
    sheet += QStringLiteral(R"(
    QPushButton#face { background: transparent; border-radius: 25px; padding: 0; }
    QPushButton:hover, QPushButton#level:hover, QPushButton#face:hover {
        background: %1;
        color: %2;
    }
    QPushButton:pressed, QPushButton#face:pressed { background: %3; }
    QPushButton#level:checked, QPushButton#accept { background: %4; color: %5; }
    QPushButton#accept:hover { background: %6; }
    )")
                 .arg(window.hover.name(), window.hoverText.name(), window.pressed.name(),
                      accent.name(), window.onAccent.name(), window.accentHover.name());
    sheet += QStringLiteral(R"(
    QPushButton#accept:disabled, QPushButton#step:disabled { background: %1; color: %2; }
    QSpinBox:disabled { color: %2; }
    QPushButton:focus, QPushButton#level:focus, QPushButton#face:focus { border: 1px solid %3; }
    QLabel#stat { font-size: 25px; font-weight: bold; }
    QLabel#status { color: %4; font-size: 13px; }
    )")
                 .arg(window.field.name(), window.disabledText.name(), window.focus.name(),
                      window.status.name());
    sheet +=
        QStringLiteral(R"(
    QSpinBox {
        border: 1px solid %1;
        background: %2;
        padding: 6px;
        border-radius: 6px;
        selection-background-color: %3;
    }
    QSpinBox:focus { border-color: %4; }
    QToolTip { background: %5; color: %6; border: 1px solid %7; padding: 4px; }
    )")
            .arg(window.border.name(), window.field.name(), window.selection.name(), accent.name(),
                 window.tooltip.name(), window.hoverText.name(), window.tooltipBorder.name());
    return sheet;
}

QString Theme::winStyle() const {
    return QStringLiteral("color: %1; font-weight: bold;").arg(accent.name());
}

QString Theme::lossStyle() const {
    return QStringLiteral("color: %1; font-weight: bold;").arg(window.error.name());
}

QString Theme::validationErrorStyle() const {
    return QStringLiteral("color: %1;").arg(window.error.name());
}
