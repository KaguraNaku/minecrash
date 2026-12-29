#pragma once

#include "art.h"
#include <QColor>
#include <QFont>
#include <QHash>
#include <QString>
#include <array>

// A default-constructed theme contains the complete built-in appearance.
struct Theme {
    QString musicId;
    QHash<Art::Symbol, QIcon> artwork;
    QColor accent{0x7ae5c6};
    QColor ink{0x14213b};

    struct WindowStyle {
        QString baseStyle = QStringLiteral("Fusion");
        QColor text{0xedf3ff};
        QColor background{0x111a2d};
        QColor dimensions{0x9faec8};
        QColor panel{0x1b2942};
        QColor panelBorder{0x2d4060};
        QColor scrollTrack{0x152137};
        QColor scrollHandle{0x526c99};
        QColor scrollHandleHover{0x7696cb};
        QColor button{0x243550};
        QColor buttonText{0xcbdaef};
        QColor hover{0x304663};
        QColor hoverText{Qt::white};
        QColor pressed{0x152136};
        QColor onAccent{0x102738};
        QColor accentHover{0xa2f5dd};
        QColor field{0x202e49};
        QColor border{0x425675};
        QColor disabledText{0x7488a9};
        QColor focus{0xffdf82};
        QColor status{0xabbdd9};
        QColor error{0xff949e};
        QColor selection{0x42618e};
        QColor tooltip{0x293b59};
        QColor tooltipBorder{0x52668b};
    } window;

    struct BoardStyle {
        struct Cover {
            QColor top;
            QColor bottom;
            QColor border;
        };
        Cover covered{QColor(0x5877ae), QColor(0x49669d), QColor(0x6988bd)};
        Cover hovered{QColor(0x759be0), QColor(0x6186c9), QColor(0x9cc5ff)};
        QColor shadow{0x2c416b};
        QColor pressed{0x354f7c};
        QColor revealed{0x0e192b};
        QColor revealedHover{0x233a5a};
        QColor gridLine{0x263b57};
        QColor frame{0x59769d};
        QColor mine{0xb5c3da};
        QColor loss{0xff5965};
        QColor lossBorder{Qt::white};
        QColor wrongFlag{0xffe4df};
        QColor question{0xffdf8b};
        QColor focus{0xffe680};
        std::array<QColor, 9> digits{Qt::transparent,  QColor(0x78c1ff), QColor(0x78e4b0),
                                     QColor(0xff838c), QColor(0xb2a1ff), QColor(0xffb163),
                                     QColor(0x59e6ee), QColor(0xff98d4), QColor(0xf5f7ff)};
        QFont::Weight digitWeight = QFont::Black;
        qreal digitScale = 0.60;
        qreal cornerRatio = 0.125;
        qreal depthRatio = 0.075;
    } board;

    struct IconColors {
        QColor highlight{0xf1f6ff};
        QColor flag{0xff737e};
        QColor flagEdge{0xffb3a6};
        QColor features{0x4b3028};
        QColor faceShadow{0xca7c32};
        QColor faceTop{0xffe998};
        QColor faceBottom{0xffbc42};
        QColor cheek{0xff9b52};
    } icons;

    [[nodiscard]] QString styleSheet() const;
    [[nodiscard]] QString winStyle() const;
    [[nodiscard]] QString lossStyle() const;
    [[nodiscard]] QString validationErrorStyle() const;
};
