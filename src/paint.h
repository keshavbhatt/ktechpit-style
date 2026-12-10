// SPDX-License-Identifier: MIT
#pragma once

#include "tk/ui/style.h"

#include <QFont>
#include <QRectF>
#include <QSize>
#include <QString>

class QPainter;
class QStyleOption;
class QWidget;

// Painting shared by the style and the parts. Not part of the module's interface.
namespace tk::ui::paint {

/// The frozen state a specimen asks for ("hover", "pressed", "focus"), for galleries.
[[nodiscard]] QString forced(const QWidget* widget);

/// The turning ring. `angle` in degrees, clockwise.
void busyRing(QPainter* painter, const QRectF& box, const QColor& colour, qreal pen, qreal angle);
/// Where the ring is in its turn now; a still 40 degrees with animations off.
[[nodiscard]] qreal ringAngle();

void checkMark(QPainter* painter, const QRectF& box, const QColor& colour, bool minus);
/// A check box or radio mark `box` large.
void indicator(QPainter* painter, const QRectF& box, bool radio, Qt::CheckState state, bool hover, bool enabled);

[[nodiscard]] QFont proFont();
[[nodiscard]] QSize proSize();
void proMark(QPainter* painter, const QRectF& box);

[[nodiscard]] QSize buttonSize(const QWidget* button, const QString& text);
void button(QPainter* painter, const QStyleOption* option, const QWidget* button, const QString& text);

/// A rounded fill, with the antialiasing it needs.
void fillRounded(QPainter* painter, const QRectF& box, qreal corner, const QColor& colour);
/// An inside edge `width` px wide.
void strokeRounded(QPainter* painter, const QRectF& box, qreal corner, const QColor& colour, qreal width);

} // namespace tk::ui::paint
