// SPDX-License-Identifier: MIT
#pragma once

#include "tk/ui/style.h"

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QString>
#include <QWidget>

namespace tk::ui {

/// One icon set: Lucide stroke icons, drawn in the colour of the text they sit with. The SVGs
/// under resources/icons are tinted when drawn and cached per name, colour, size and scale.
namespace icons {

[[nodiscard]] bool exists(const QString& name);
/// A pixmap `size` logical px square for a screen of `devicePixelRatio`. `stroke` is the line
/// width on the 24 grid (2, or 1.75 for the large size).
[[nodiscard]] QPixmap pixmap(const QString& name, const QColor& color, int size, qreal devicePixelRatio = 1.0,
                             qreal stroke = 2.0);
/// A QIcon in `tone` (faded when disabled) that follows a theme switch: for menu items and
/// actions.
[[nodiscard]] QIcon themed(const QString& name, Tone tone = Tone::Muted);
/// A tinted copy of the SVG on disk, for style sheet url() references.
[[nodiscard]] QString tintedFile(const QString& name, const QColor& color);

} // namespace icons

/// An icon that is not a button: no hover shade, no pointer change, hidden from screen readers.
class Icon : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(Icon)

public:
    Icon(const QString& name, Tone tone, int size, QWidget* parent = nullptr);
    ~Icon() override;

    void setIcon(const QString& name);
    void setTone(Tone tone);
    /// Makes the widget `height` px tall with the icon in its middle: beside a block of words,
    /// pass the height of their first line and align both to the top.
    void setLineHeight(int height);
    [[nodiscard]] QString icon() const { return m_name; }
    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_name;
    Tone m_tone;
    int m_size;
    int m_line = 0;
};

} // namespace tk::ui
