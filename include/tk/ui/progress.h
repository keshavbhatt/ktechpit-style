// SPDX-License-Identifier: MIT
#pragma once

#include "tk/ui/style.h"

#include <QString>
#include <QWidget>

class QLabel;
class QTimer;

namespace tk::ui {

/// The turning ring that says work is under way. Always shown with words. It stands still when
/// the desktop has animations turned off: the words carry the state.
class BusyRing : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(BusyRing)

public:
    /// `large`: 28 px, centred in an empty area; otherwise 16 px, beside a line.
    explicit BusyRing(bool large = false, QWidget* parent = nullptr);
    ~BusyRing() override;

    void setTone(Tone tone);
    void setLineHeight(int height);
    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    QTimer* m_timer;
    Tone m_tone = Tone::Accent;
    bool m_large;
    int m_line = 0;
};

/// A ring with its words: beside a line, or (`centered`) in the middle of an empty area with the
/// line under it.
QWidget* busyLine(const QString& text, bool centered = false, QWidget* parent = nullptr);

/// Work whose amount is known: words at the left, the count at the right in fixed-width digits,
/// a 4 px track below. With the amount unknown, a piece travels along the track.
class ProgressLine : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ProgressLine)

public:
    explicit ProgressLine(const QString& words = {}, QWidget* parent = nullptr);
    ~ProgressLine() override;

    void setWords(const QString& words);
    /// "1 of 2 done": the count beside the words.
    void setCount(const QString& count);
    /// 0 to 1; a negative value means the amount is not known.
    void setFraction(qreal fraction);
    [[nodiscard]] qreal fraction() const { return m_fraction; }
    [[nodiscard]] QString words() const;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QLabel* m_words;
    QLabel* m_count;
    QWidget* m_track;
    QTimer* m_timer;
    qreal m_fraction = 0.0;
};

} // namespace tk::ui
