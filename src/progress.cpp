// SPDX-License-Identifier: MIT
#include "tk/ui/progress.h"

#include "internal.h"
#include "paint.h"
#include "tk/ui/text.h"

#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace tk::ui {

namespace {

constexpr int kFrameMs = 16;
constexpr int kPassMs = 1400;
constexpr int kTrackHeight = 4;

} // namespace

BusyRing::BusyRing(bool large, QWidget* parent)
    : QWidget(parent)
    , m_timer(new QTimer(this))
    , m_large(large)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    m_timer->setInterval(kFrameMs);
    connect(m_timer, &QTimer::timeout, this, qOverload<>(&QWidget::update));
}

BusyRing::~BusyRing() = default;

void BusyRing::setTone(Tone tone)
{
    m_tone = tone;
    update();
}

void BusyRing::setLineHeight(int height)
{
    m_line = height;
    updateGeometry();
}

QSize BusyRing::sizeHint() const
{
    const int side = m_large ? size::iconLarge() : size::icon();
    return {side, std::max(side, m_line)};
}

void BusyRing::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    if (!internal::isStill()) {
        m_timer->start();
    }
}

void BusyRing::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    m_timer->stop();
}

void BusyRing::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    const int side = m_large ? size::iconLarge() : size::icon();
    const QRectF box((width() - side) / 2.0, (height() - side) / 2.0, side, side);
    paint::busyRing(&p, box, color(m_tone), m_large ? 3.0 : 2.0, paint::ringAngle());
}

QWidget* busyLine(const QString& text, bool centered, QWidget* parent)
{
    auto* line = new QWidget(parent);
    auto* ring = new BusyRing(centered, line);
    auto* words = label(text, Role::Body, Tone::Muted, line);
    words->setObjectName(u"busyWords"_s);
    if (centered) {
        auto* column = new QVBoxLayout(line);
        column->setContentsMargins(0, 0, 0, 0);
        column->setSpacing(gap::items());
        column->addWidget(ring, 0, Qt::AlignHCenter);
        words->setAlignment(Qt::AlignHCenter);
        words->setWordWrap(true);
        column->addWidget(words);
    } else {
        auto* row = new QHBoxLayout(line);
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(gap::related());
        row->addWidget(ring);
        row->addWidget(words, 1);
    }
    return line;
}

namespace {

class Track : public QWidget
{
public:
    explicit Track(ProgressLine* owner)
        : QWidget(owner)
        , m_owner(owner)
    {
        setFixedHeight(kTrackHeight);
    }

protected:
    void paintEvent(QPaintEvent* /*event*/) override
    {
        const Tokens& t = tokens();
        QPainter p(this);
        const QRectF whole(rect());
        paint::fillRounded(&p, whole, 2, t.track);
        const qreal fraction = m_owner->fraction();
        if (fraction >= 0) {
            if (fraction > 0) {
                paint::fillRounded(&p, QRectF(0, 0, whole.width() * std::min(fraction, 1.0), whole.height()), 2,
                                   t.accentStrong);
            }
            return;
        }
        const qreal piece = whole.width() * 0.35;
        qreal x = whole.width() * 0.30;
        if (!internal::isStill()) {
            const qreal pass = static_cast<qreal>(QDateTime::currentMSecsSinceEpoch() % kPassMs) / kPassMs;
            x = (pass * (whole.width() + piece)) - piece;
        }
        p.setClipRect(whole);
        paint::fillRounded(&p, QRectF(x, 0, piece, whole.height()), 2, t.accentStrong);
    }

private:
    ProgressLine* m_owner;
};

} // namespace

ProgressLine::ProgressLine(const QString& words, QWidget* parent)
    : QWidget(parent)
    , m_words(label(words, Role::Body, Tone::Text, this))
    , m_count(new NumberLabel({}, Role::Body, this))
    , m_track(new Track(this))
    , m_timer(new QTimer(this))
{
    setTone(m_count, Tone::Muted);
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(gap::related());
    auto* row = new QHBoxLayout;
    row->setSpacing(gap::items());
    m_words->setWordWrap(true);
    row->addWidget(m_words, 1);
    row->addWidget(m_count, 0, Qt::AlignBottom);
    column->addLayout(row);
    column->addWidget(m_track);
    m_timer->setInterval(kFrameMs);
    connect(m_timer, &QTimer::timeout, m_track, qOverload<>(&QWidget::update));
    setAccessibleName(words);
}

ProgressLine::~ProgressLine() = default;

void ProgressLine::setWords(const QString& words)
{
    m_words->setText(words);
    setAccessibleName(words);
}

QString ProgressLine::words() const
{
    return m_words->text();
}

void ProgressLine::setCount(const QString& count)
{
    m_count->setText(count);
    setAccessibleDescription(count);
}

void ProgressLine::setFraction(qreal fraction)
{
    m_fraction = fraction;
    if (fraction < 0 && !internal::isStill()) {
        m_timer->start();
    } else {
        m_timer->stop();
    }
    m_track->update();
}

void ProgressLine::paintEvent(QPaintEvent* /*event*/) {}

} // namespace tk::ui
