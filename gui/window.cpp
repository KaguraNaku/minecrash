#include "window.h"
#include "app/languages.h"
#include "art.h"
#include "minefield.h"
#include <QActionGroup>
#include <QButtonGroup>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QGuiApplication>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <limits>

namespace {
// Space for the header, counters, footer and borders around the playing area.
constexpr QSize frameSpace(62, 224);
constexpr QSize compactSize(458, 380);

constexpr auto gameStyle = R"(
    QWidget {
        color: #edf3ff;
        font-size: 14px;
    }
    QWidget#window, QDialog { background: #111a2d; }
    QLabel#title { font-size: 23px; font-weight: 800; }
    QLabel#dimensions { color: #9faec8; font-size: 12px; }
    QFrame#levels, QFrame#panel {
        background: #1b2942;
        border: 1px solid #2d4060;
        border-radius: 12px;
    }
    QFrame#panel { border-radius: 18px; }
    QScrollArea, QScrollArea > QWidget > QWidget {
        border: none;
        background: transparent;
    }
    QScrollArea::corner { background: #1b2942; }
    QScrollBar { background: #152137; border: none; border-radius: 5px; }
    QScrollBar:vertical { width: 10px; }
    QScrollBar:horizontal { height: 10px; }
    QScrollBar::handle { background: #526c99; border-radius: 5px; }
    QScrollBar::handle:vertical { min-height: 30px; }
    QScrollBar::handle:horizontal { min-width: 30px; }
    QScrollBar::handle:hover { background: #7696cb; }
    QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; }
    QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
    QPushButton {
        background: #243550;
        color: #cbdaef;
        border: 1px solid transparent;
        border-radius: 8px;
        padding: 6px 12px;
        font-weight: 600;
    }
    QPushButton#level { background: transparent; padding: 5px 10px; }
    QPushButton#step { padding: 0; font-size: 18px; }
    QPushButton#help, QPushButton#language { border-radius: 17px; padding: 0; font-size: 18px; }
    QPushButton#language::menu-indicator { image: none; width: 0; height: 0; }
    QMenu { background: #1b2942; border: 1px solid #425675; padding: 5px; }
    QMenu::item { padding: 8px 22px 8px 32px; border-radius: 6px; }
    QMenu::item:selected { background: #304663; }
    QMenu::item:checked { color: #7ae5c6; font-weight: bold; }
    QMenu::separator { height: 1px; background: #425675; margin: 4px 8px; }
    QPushButton#face { background: transparent; border-radius: 25px; padding: 0; }
    QPushButton:hover, QPushButton#level:hover, QPushButton#face:hover {
        background: #304663;
        color: white;
    }
    QPushButton:pressed, QPushButton#face:pressed { background: #152136; }
    QPushButton#level:checked, QPushButton#accept { background: #7ae5c6; color: #102738; }
    QPushButton#accept:hover { background: #a2f5dd; }
    QPushButton#accept:disabled, QPushButton#step:disabled { background: #202e49; color: #7488a9; }
    QSpinBox:disabled { color: #7488a9; }
    QPushButton:focus, QPushButton#level:focus, QPushButton#face:focus { border: 1px solid #ffdf82; }
    QLabel#stat { font-size: 25px; font-weight: bold; }
    QLabel#status { color: #abbdd9; font-size: 13px; }
    QSpinBox {
        border: 1px solid #425675;
        background: #202e49;
        padding: 6px;
        border-radius: 6px;
        selection-background-color: #42618e;
    }
    QSpinBox:focus { border-color: #7ae5c6; }
    QToolTip { background: #293b59; color: white; border: 1px solid #52668b; padding: 4px; }
)";

QLabel* image(Art::Symbol symbol, int side) {
    auto* label = new QLabel;
    label->setPixmap(Art::icon(symbol).pixmap(QSize(side, side)));
    return label;
}

QPushButton* button(const QString& text, const QString& name) {
    auto* result = new QPushButton(text);
    result->setObjectName(name);
    result->setCursor(Qt::PointingHandCursor);
    return result;
}

QDialogButtonBox* dialogActions(QDialog& dialog, const QString& accept, bool cancel = false) {
    auto* buttons = new QDialogButtonBox;
    if (cancel) {
        auto* dismiss = buttons->addButton(Window::tr("Cancel"), QDialogButtonBox::RejectRole);
        dismiss->setAutoDefault(false);
    }
    auto* ok = buttons->addButton(QDialogButtonBox::Ok);
    ok->setText(accept);
    ok->setObjectName("accept");
    ok->setDefault(true);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    return buttons;
}

QSpinBox* addNumber(QFormLayout& form, const QString& label) {
    auto* controls = new QWidget;
    auto* row = new QHBoxLayout(controls);
    row->setContentsMargins(0, 0, 0, 0);
    auto* number = new QSpinBox;
    number->setButtonSymbols(QAbstractSpinBox::NoButtons);
    number->setAccessibleName(label);
    row->addWidget(number, 1);
    for (int step : {-1, 1}) {
        auto* control = button(step < 0 ? QStringLiteral("−") : QStringLiteral("+"), "step");
        control->setFixedSize(34, 34);
        control->setAccessibleName(
            (step < 0 ? Window::tr("Decrease %1") : Window::tr("Increase %1")).arg(label));
        control->setFocusPolicy(Qt::NoFocus);
        control->setAutoRepeat(true);
        control->setAutoDefault(false);
        QObject::connect(control, &QPushButton::clicked, number, [=] { number->stepBy(step); });
        row->addWidget(control);
    }
    form.addRow(label, controls);
    return number;
}
} // namespace

Window::Window(const Minesweeper& game, const Languages& languages)
    : game_(game), systemLanguageName_(languages.systemLanguageName()), content_(new QWidget),
      field_(new Minefield(game)), scroll_(new QScrollArea), levels_(new QButtonGroup(this)),
      title_(new QLabel), dimensions_(new QLabel), remaining_(new QLabel), time_(new QLabel),
      status_(new QLabel), face_(button({}, "face")), help_(button("?", "help")),
      language_(button({}, "language")), again_(button({}, "restart")) {
    setObjectName("window");
    setStyleSheet(QString::fromLatin1(gameStyle));
    auto* outer = new QHBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(content_);
    auto* layout = new QVBoxLayout(content_);
    layout->setContentsMargins(20, 16, 20, 14);
    layout->setSpacing(14);

    auto* header = new QHBoxLayout;
    header->setSpacing(10);
    header->addWidget(image(Art::Symbol::Logo, 38));
    auto* brand = new QVBoxLayout;
    brand->setSpacing(0);
    title_->setObjectName("title");
    dimensions_->setObjectName("dimensions");
    brand->addWidget(title_);
    brand->addWidget(dimensions_);
    header->addLayout(brand);
    header->addStretch();

    auto* selector = new QFrame;
    selector->setObjectName("levels");
    auto* tabs = new QHBoxLayout(selector);
    tabs->setContentsMargins(4, 4, 4, 4);
    tabs->setSpacing(2);
    for (int i = 0; i < static_cast<int>(Difficulty::Count); ++i) {
        auto* tab = button({}, "level");
        tab->setCheckable(true);
        levels_->addButton(tab, i);
        tabs->addWidget(tab);
    }
    connect(levels_, &QButtonGroup::idClicked, this, &Window::chooseDifficulty);
    header->addWidget(selector);
    setupLanguageMenu(languages);
    header->addWidget(language_);
    help_->setFixedSize(34, 34);
    connect(help_, &QPushButton::clicked, this, &Window::showHelp);
    header->addWidget(help_);
    layout->addLayout(header);

    auto* panel = new QFrame;
    panel->setObjectName("panel");
    auto* play = new QVBoxLayout(panel);
    play->setContentsMargins(10, 6, 10, 10);
    play->setSpacing(6);
    auto* counters = new QHBoxLayout;
    counters->setContentsMargins(8, 0, 8, 0);
    for (auto* value : {remaining_, time_}) {
        value->setObjectName("stat");
        value->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    }
    auto* left = new QHBoxLayout;
    left->addWidget(image(Art::Symbol::Flag, 27));
    left->addWidget(remaining_);
    left->addStretch();
    counters->addLayout(left, 1);
    face_->setFixedSize(52, 52);
    face_->setIconSize(QSize(42, 42));
    connect(face_, &QPushButton::clicked, this, &Window::restartRequested);
    counters->addWidget(face_);
    auto* right = new QHBoxLayout;
    right->addStretch();
    right->addWidget(image(Art::Symbol::Clock, 24));
    right->addWidget(time_);
    counters->addLayout(right, 1);
    play->addLayout(counters);
    scroll_->setFrameShape(QFrame::NoFrame);
    scroll_->setFocusPolicy(Qt::NoFocus);
    scroll_->setWidgetResizable(true);
    scroll_->setWidget(field_);
    field_->setAutoFillBackground(false);
    play->addWidget(scroll_, 1);
    layout->addWidget(panel, 1);

    auto* footer = new QHBoxLayout;
    status_->setObjectName("status");
    footer->addWidget(status_, 1);
    again_->setIcon(Art::icon(Art::Symbol::Restart));
    again_->setIconSize(QSize(18, 18));
    connect(again_, &QPushButton::clicked, this, &Window::restartRequested);
    footer->addWidget(again_);
    layout->addLayout(footer);

    new QShortcut(QKeySequence(Qt::Key_F1), this, this, &Window::showHelp);
    new QShortcut(QKeySequence(Qt::Key_F2), this, this, &Window::restartRequested);
    connect(field_, &Minefield::pressing, this, &Window::updateFace);
    connect(field_, &Minefield::activated, this, &Window::cellActivated);
    connect(field_, &Minefield::cursorMoved, this,
            [this](QPoint center) { scroll_->ensureVisible(center.x(), center.y()); });
    retranslate();
}

void Window::setupLanguageMenu(const Languages& languages) {
    language_->setFixedSize(34, 34);
    language_->setIcon(Art::icon(Art::Symbol::Globe));
    language_->setIconSize(QSize(22, 22));
    auto* menu = new QMenu(language_);
    auto* group = new QActionGroup(menu);
    group->setExclusive(true);
    const auto addChoice = [&](const QString& name, const QString& id) {
        auto* action = menu->addAction(name);
        action->setCheckable(true);
        action->setData(id);
        group->addAction(action);
        action->setChecked(id == languages.preference());
        return action;
    };
    followSystem_ = addChoice({}, {});
    menu->addSeparator();
    for (const auto& choice : languages.choices())
        addChoice(choice.name, choice.id);
    connect(group, &QActionGroup::triggered, this,
            [this](QAction* action) { emit languageRequested(action->data().toString()); });
    language_->setMenu(menu);
    new QShortcut(QKeySequence(Qt::ALT | Qt::Key_L), this, language_, &QPushButton::showMenu);
}

void Window::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        retranslate();
}

void Window::retranslate() {
    setWindowTitle(QGuiApplication::applicationDisplayName());
    title_->setText(windowTitle());
    levels_->button(static_cast<int>(Difficulty::Easy))->setText(tr("Easy"));
    levels_->button(static_cast<int>(Difficulty::Normal))->setText(tr("Normal"));
    levels_->button(static_cast<int>(Difficulty::Hard))->setText(tr("Hard"));
    levels_->button(static_cast<int>(Difficulty::Custom))->setText(tr("Custom"));
    language_->setToolTip(tr("Language (Alt+L)"));
    language_->setAccessibleName(tr("Language"));
    //: %1 is the language the game will use, in that language's own script.
    followSystem_->setText(tr("Follow system (%1)").arg(systemLanguageName_));
    help_->setToolTip(tr("How to play and shortcuts (F1)"));
    help_->setAccessibleName(tr("How to play and shortcuts"));
    remaining_->setToolTip(tr("Total mines minus flags placed"));
    remaining_->setAccessibleName(tr("Mines remaining"));
    time_->setToolTip(tr("Time since the game started"));
    time_->setAccessibleName(tr("Elapsed time"));
    face_->setToolTip(tr("Restart (F2)"));
    face_->setAccessibleName(tr("Restart"));
    again_->setToolTip(tr("Restart (F2)"));
    again_->setText(tr("Restart"));
    updateDimensions();
    updateIndicators();
    fitContent();
}

void Window::updateDimensions() {
    const auto& board = game_.getBoard();
    dimensions_->setText(tr("%1 × %2  ·  Mines: %3")
                             .arg(board.getCols())
                             .arg(board.getRows())
                             .arg(board.getMineCount()));
}

void Window::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    fitContent();
}

void Window::fitContent() {
    const auto& board = game_.getBoard();
    const QSize cells(board.getCols(), board.getRows());
    const QSize room = size() - frameSpace;
    QSize grid = cells.scaled(room, Qt::KeepAspectRatio).expandedTo(field_->minimumSize());
    // A scrollbar on one axis should not steal space from an otherwise fitting row or column.
    if (grid.height() > room.height())
        grid.rwidth() += scroll_->verticalScrollBar()->sizeHint().width();
    if (grid.width() > room.width())
        grid.rheight() += scroll_->horizontalScrollBar()->sizeHint().height();
    content_->setMaximumSize(
        (grid + frameSpace).expandedTo(compactSize).expandedTo(content_->minimumSizeHint()));
}

bool Window::retryStart(const QString& reason) {
    QMessageBox dialog(QMessageBox::Critical, windowTitle(), tr("Could not start the game."),
                       QMessageBox::NoButton, this);
    dialog.setTextFormat(Qt::PlainText);
    dialog.setInformativeText(reason);
    auto* retry = dialog.addButton(tr("Retry"), QMessageBox::AcceptRole);
    dialog.addButton(tr("Quit"), QMessageBox::RejectRole);
    dialog.setDefaultButton(retry);
    dialog.exec();
    return dialog.clickedButton() == retry;
}

void Window::showDifficulty(Difficulty difficulty) {
    selected_ = difficulty;
    levels_->button(static_cast<int>(selected_))->setChecked(true);
    updateDimensions();
    const auto& board = game_.getBoard();
    const int rows = board.getRows();
    const int cols = board.getCols();
    if (!isMaximized() && !isFullScreen()) {
        const int side = std::max(rows, cols) <= 10 ? 52 : cols <= 16 ? 35 : 32;
        const QRect available = screen()->availableGeometry();
        const QPoint center = frameGeometry().center();
        resize((QSize(cols * side, rows * side) + frameSpace)
                   .expandedTo(compactSize)
                   .expandedTo(content_->minimumSizeHint())
                   .boundedTo(available.size() - QSize(40, 80)));
        if (isVisible()) {
            auto frame = frameGeometry();
            frame.moveCenter(center);
            move(std::max(available.left(),
                          std::min(frame.left(), available.right() - frame.width() + 1)),
                 std::max(available.top(),
                          std::min(frame.top(), available.bottom() - frame.height() + 1)));
        }
    }
    fitContent();
}

void Window::resetView() {
    field_->reset();
    field_->setFocus();
    scroll_->horizontalScrollBar()->setValue(0);
    scroll_->verticalScrollBar()->setValue(0);
    updateIndicators();
}

void Window::chooseDifficulty(int id) {
    const auto next = static_cast<Difficulty>(id);
    if (next == Difficulty::Custom)
        chooseCustom();
    else if (next != selected_)
        emit difficultyRequested(next);
    levels_->button(static_cast<int>(selected_))->setChecked(true);
    field_->setFocus();
}

void Window::chooseCustom() {
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Custom board"));
    dialog.setMinimumWidth(300);
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(20, 20, 20, 20);
    form->setSpacing(12);
    const auto& board = game_.getBoard();
    auto* rows = addNumber(*form, tr("Rows"));
    auto* cols = addNumber(*form, tr("Columns"));
    auto* mines = addNumber(*form, tr("Mines"));
    rows->setRange(1, std::numeric_limits<uint8_t>::max());
    cols->setRange(1, std::numeric_limits<uint8_t>::max());
    mines->setRange(0, std::numeric_limits<uint16_t>::max());
    rows->setValue(board.getRows());
    cols->setValue(board.getCols());
    mines->setValue(board.getMineCount());
    auto* limit = new QLabel;
    limit->setObjectName("dimensions");
    auto* buttons = dialogActions(dialog, tr("Start game"), true);
    const auto selection = [=] {
        return CustomBoard{rows->value(), cols->value(), mines->value()};
    };
    const auto updateOptions = [=] {
        const auto config = selection();
        const bool valid = config.valid();
        const auto maximum = CustomBoard::maxMines(config.rows, config.cols);
        auto* start = buttons->button(QDialogButtonBox::Ok);
        start->setEnabled(valid);
        start->setDefault(valid);
        mines->parentWidget()->setEnabled(maximum.has_value());
        limit->setStyleSheet(valid ? QString{} : QStringLiteral("color: #ff949e;"));
        limit->setText(maximum ? tr("Mine count range: 1–%1").arg(*maximum)
                               : tr("Choose a larger board to place mines."));
    };
    for (auto* input : {rows, cols, mines})
        connect(input, &QSpinBox::valueChanged, &dialog, updateOptions);
    updateOptions();
    form->addRow(limit);
    form->addRow(buttons);
    if (dialog.exec() == QDialog::Accepted)
        emit customRequested(selection());
}

void Window::showHelp() {
    QDialog dialog(this);
    dialog.setWindowTitle(tr("How to play and shortcuts"));
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(22, 20, 22, 20);
    form->setSpacing(14);
    form->addRow(new QLabel(tr("Reveal every safe square to win.\n"
                               "Each number counts the mines in the eight surrounding squares.")));
    form->addRow(tr("Left click / Space"), new QLabel(tr("Reveal a square")));
    form->addRow(tr("Right click / F"), new QLabel(tr("Flag → Question mark → Unmarked")));
    form->addRow(tr("Middle click / Double click / Enter"),
                 new QLabel(tr("Clear neighbors of a number")));
    form->addRow(
        new QLabel(tr("When nearby flags match the number, clear the remaining neighbors.\n"
                      "A misplaced flag can make you hit a mine.")));
    form->addRow(tr("Arrow keys"), new QLabel(tr("Move the cursor")));
    form->addRow(tr("Smiley / F2"), new QLabel(tr("Restart")));
    form->addRow(QStringLiteral("Alt+L"), new QLabel(tr("Language")));
    form->addRow(dialogActions(dialog, tr("Got it")));
    dialog.exec();
    field_->setFocus();
}

void Window::updateFace(bool pressing) {
    Art::Symbol expression = pressing ? Art::Symbol::Surprised : Art::Symbol::Smile;
    if (game_.getGameState() == GameState::Won)
        expression = Art::Symbol::Won;
    if (game_.getGameState() == GameState::Lost)
        expression = Art::Symbol::Lost;
    face_->setIcon(Art::icon(expression));
}

void Window::showTime(qint64 seconds) {
    time_->setText(QStringLiteral("%1:%2")
                       .arg(seconds / 60, 2, 10, QChar('0'))
                       .arg(seconds % 60, 2, 10, QChar('0')));
}

void Window::refreshCell(uint16_t index) {
    field_->updateCell(index);
    updateCounter();
}

void Window::refreshBoard(uint16_t activatedCell) {
    if (game_.getGameState() == GameState::Lost && !field_->lossCell())
        field_->markLoss(activatedCell);
    field_->update();
    updateIndicators();
}

void Window::updateCounter() {
    const int count = game_.getBoard().getMineCounter();
    remaining_->setText(QStringLiteral("%1").arg(count, 3, 10, QChar('0')));
}

void Window::updateIndicators() {
    updateCounter();
    updateFace(false);
    const auto state = game_.getGameState();
    if (state == GameState::Won) {
        status_->setStyleSheet("color: #7ae5c6; font-weight: bold;");
        status_->setText(tr("You won! All safe squares are open."));
    } else if (state == GameState::Lost) {
        status_->setStyleSheet("color: #ff949e; font-weight: bold;");
        if (const auto index = field_->lossCell()) {
            const auto& board = game_.getBoard();
            const auto [row, col] = board.toCoordinate(*index);
            const auto message = board.isMine(*index) ? tr("Mine hit at row %1, column %2.")
                                                      : tr("Clear failed at row %1, column %2.");
            status_->setText(message.arg(row + 1).arg(col + 1));
        } else {
            status_->setText(tr("You hit a mine. Game over!"));
        }
    } else {
        status_->setStyleSheet({});
        status_->setText(tr("Left to reveal   ·   Right to mark   ·   Middle to clear"));
    }
}
