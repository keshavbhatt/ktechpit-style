// SPDX-License-Identifier: MIT
#include "tk/ui/icons.h"

#include <QDir>
#include <QFile>
#include <QHash>
#include <QIconEngine>
#include <QPainter>
#include <QSvgRenderer>
#include <QTemporaryDir>

#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;

namespace tk::ui {

namespace icons {

namespace {

QByteArray tintedSvg(const QString& name, const QColor& color, qreal stroke)
{
    QFile file(u":/tk/icons/"_s + name + u".svg"_s);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QByteArray svg = file.readAll();
    svg.replace("currentColor", color.name(QColor::HexRgb).toLatin1());
    if (!qFuzzyCompare(stroke, 2.0)) {
        svg.replace("stroke-width=\"2\"", QByteArray("stroke-width=\"" + QByteArray::number(stroke) + "\""));
    }
    return svg;
}

class GlyphEngine : public QIconEngine
{
public:
    GlyphEngine(QString name, Tone tone)
        : m_name(std::move(name))
        , m_tone(tone)
    {}

    void paint(QPainter* painter, const QRect& rect, QIcon::Mode mode, QIcon::State state) override
    {
        const qreal dpr = painter->device() != nullptr ? painter->device()->devicePixelRatioF() : 1.0;
        painter->drawPixmap(rect, scaledPixmap(rect.size(), mode, state, dpr));
    }

    QPixmap pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize& size, QIcon::Mode mode, QIcon::State /*state*/, qreal scale) override
    {
        QColor c = color(m_tone);
        if (mode == QIcon::Disabled) {
            c = color(Tone::Faint);
            c.setAlphaF(0.55F);
        }
        return icons::pixmap(m_name, c, std::min(size.width(), size.height()), scale);
    }

    [[nodiscard]] QIconEngine* clone() const override { return new GlyphEngine(*this); }
    [[nodiscard]] QString key() const override { return u"tk-glyph"_s; }

private:
    QString m_name;
    Tone m_tone;
};

} // namespace

bool exists(const QString& name)
{
    return QFile::exists(u":/tk/icons/"_s + name + u".svg"_s);
}

QPixmap pixmap(const QString& name, const QColor& color, int size, qreal devicePixelRatio, qreal stroke)
{
    static QHash<QString, QPixmap> cache;
    if (size <= 0 || name.isEmpty()) {
        return {};
    }
    const QString key = name + u'|' + color.name(QColor::HexArgb) + u'|' + QString::number(size) + u'|' +
                        QString::number(devicePixelRatio) + u'|' + QString::number(stroke);
    if (const auto it = cache.constFind(key); it != cache.constEnd()) {
        return it.value();
    }
    QSvgRenderer renderer(tintedSvg(name, color, stroke));
    QPixmap pm(QSize(size, size) * devicePixelRatio);
    pm.setDevicePixelRatio(devicePixelRatio);
    pm.fill(Qt::transparent);
    if (renderer.isValid()) {
        QPainter painter(&pm);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setOpacity(color.alphaF());
        renderer.render(&painter, QRectF(0, 0, size, size));
    }
    cache.insert(key, pm);
    return pm;
}

QIcon themed(const QString& name, Tone tone)
{
    return QIcon(new GlyphEngine(name, tone));
}

QString tintedFile(const QString& name, const QColor& color)
{
    static std::unique_ptr<QTemporaryDir> folder;
    if (!folder) {
        folder = std::make_unique<QTemporaryDir>();
    }
    const QString path = folder->path() + u'/' + name + u'-' + color.name(QColor::HexRgb).mid(1) + u".svg"_s;
    if (!QFile::exists(path)) {
        QFile file(path);
        if (file.open(QIODevice::WriteOnly)) {
            file.write(tintedSvg(name, color, 2.0));
        }
    }
    return path;
}

} // namespace icons

Icon::Icon(const QString& name, Tone tone, int size, QWidget* parent)
    : QWidget(parent)
    , m_name(name)
    , m_tone(tone)
    , m_size(size)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

Icon::~Icon() = default;

void Icon::setIcon(const QString& name)
{
    m_name = name;
    update();
}

void Icon::setTone(Tone tone)
{
    m_tone = tone;
    update();
}

void Icon::setLineHeight(int height)
{
    m_line = height;
    updateGeometry();
}

QSize Icon::sizeHint() const
{
    return {m_size, std::max(m_size, m_line)};
}

void Icon::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    if (!isEnabled()) {
        p.setOpacity(0.55);
    }
    const qreal stroke = m_size >= size::iconLarge() ? 1.75 : 2.0;
    const QColor c = color(isEnabled() ? m_tone : Tone::Faint);
    p.drawPixmap(QPointF((width() - m_size) / 2.0, (height() - m_size) / 2.0),
                 icons::pixmap(m_name, c, m_size, devicePixelRatioF(), stroke));
}

} // namespace tk::ui
