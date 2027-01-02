// SPDX-License-Identifier: MIT
#include "tk/ui/drawing.h"

#include "internal.h"
#include "tk/ui/style.h"
#include "tk/ui/tokens.h"

#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QPainter>
#include <QTimerEvent>

#include <thorvg_capi.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;

namespace tk::ui {

namespace {

constexpr int kTickMs = 8; // twice a 60 Hz frame, so none is missed; a picture is drawn only when it changes

struct Role
{
    QLatin1StringView name;
    QColor Tokens::* color;
};

// The solid colours: a Lottie colour has no see-through part.
constexpr std::array kRoles{
    Role{"bg"_L1, &Tokens::bg},
    Role{"panel"_L1, &Tokens::panel},
    Role{"elevated"_L1, &Tokens::elevated},
    Role{"sunk"_L1, &Tokens::sunk},
    Role{"border"_L1, &Tokens::border},
    Role{"borderRaised"_L1, &Tokens::borderRaised},
    Role{"outline"_L1, &Tokens::outline},
    Role{"track"_L1, &Tokens::track},
    Role{"text"_L1, &Tokens::text},
    Role{"muted"_L1, &Tokens::muted},
    Role{"faint"_L1, &Tokens::faint},
    Role{"accent"_L1, &Tokens::accent},
    Role{"accentStrong"_L1, &Tokens::accentStrong},
    Role{"accentSoft"_L1, &Tokens::accentSoft},
    Role{"accentText"_L1, &Tokens::accentText},
    Role{"success"_L1, &Tokens::success},
    Role{"successSoft"_L1, &Tokens::successSoft},
    Role{"warning"_L1, &Tokens::warning},
    Role{"danger"_L1, &Tokens::danger},
    Role{"info"_L1, &Tokens::info},
};

using Colors = std::array<QRgb, kRoles.size()>;

Colors colorsOf(const Tokens& tokens)
{
    Colors colors{};
    std::ranges::transform(kRoles, colors.begin(), [&tokens](const Role& role) { return (tokens.*role.color).rgb(); });
    return colors;
}

QJsonValue painted(const QJsonValue& value, const Colors& colors)
{
    if (value.isArray()) {
        QJsonArray array = value.toArray();
        for (QJsonValueRef each : array) {
            if (each.isArray() || each.isObject()) {
                each = painted(each, colors);
            }
        }
        return array;
    }
    QJsonObject object = value.toObject();
    for (auto it = object.begin(); it != object.end(); ++it) {
        if (it.value().isArray() || it.value().isObject()) {
            it.value() = painted(it.value(), colors);
        }
    }
    const QString type = object.value("ty"_L1).toString();
    if (type == "fl"_L1 || type == "st"_L1) {
        const auto role = std::ranges::find(kRoles, object.value("nm"_L1).toString(), &Role::name);
        if (role != kRoles.end()) {
            const QColor color = QColor::fromRgb(colors.at(static_cast<std::size_t>(role - kRoles.begin())));
            object.insert("c"_L1, QJsonObject{{"a"_L1, 0}, {"k"_L1, QJsonArray{color.redF(), color.greenF(), color.blueF(), 1}}});
        }
    }
    return object;
}

} // namespace

/// One Lottie file in ThorVG, drawn into a picture of its own.
class MovingDrawing::Engine
{
    Q_DISABLE_COPY_MOVE(Engine)

public:
    explicit Engine(QJsonObject art)
        : m_art(std::move(art))
        , m_size(m_art.value("w"_L1).toDouble(), m_art.value("h"_L1).toDouble())
        , m_rate(m_art.value("fr"_L1).toDouble())
        , m_last(static_cast<int>(std::ceil(m_art.value("op"_L1).toDouble() - m_art.value("ip"_L1).toDouble())) - 1)
    {
        tvg_engine_init(0);
        m_canvas = tvg_swcanvas_create(TVG_ENGINE_OPTION_DEFAULT);
        if (!m_size.isEmpty() && m_rate > 0 && m_last > 0) {
            load(colorsOf(tokens()));
        }
    }

    ~Engine()
    {
        unload();
        tvg_canvas_destroy(m_canvas);
        tvg_engine_term();
    }

    [[nodiscard]] bool isReadable() const { return m_animation != nullptr; }
    [[nodiscard]] QSizeF size() const { return m_size; }
    [[nodiscard]] int last() const { return m_last; }
    [[nodiscard]] int frameAt(qint64 ms) const
    {
        return static_cast<int>(std::min(static_cast<double>(ms) * m_rate / 1000.0, static_cast<double>(m_last)));
    }

    /// The picture of `frame`, `size` device px large, in the colours of `tokens`.
    const QImage& picture(int frame, QSize size, const Tokens& tokens)
    {
        if (const Colors colors = colorsOf(tokens); colors != m_colors) {
            load(colors);
        }
        if (m_image.size() != size) {
            m_image = QImage(size, QImage::Format_ARGB32_Premultiplied);
            m_image.fill(Qt::transparent);
            fit();
        }
        if (m_animation != nullptr && frame != m_drawn) {
            tvg_animation_set_frame(m_animation, static_cast<float>(frame));
            tvg_canvas_update(m_canvas);
            tvg_canvas_draw(m_canvas, true);
            tvg_canvas_sync(m_canvas);
            m_drawn = frame;
        }
        return m_image;
    }

private:
    void load(const Colors& colors)
    {
        unload();
        m_colors = colors;
        const QByteArray json = QJsonDocument(painted(m_art, colors).toObject()).toJson(QJsonDocument::Compact);
        m_animation = tvg_animation_new();
        Tvg_Paint picture = tvg_animation_get_picture(m_animation);
        if (tvg_picture_load_data(picture, json.constData(), static_cast<uint32_t>(json.size()), "lottie", nullptr, true)
            != TVG_RESULT_SUCCESS) {
            tvg_animation_del(m_animation);
            m_animation = nullptr;
            return;
        }
        tvg_canvas_add(m_canvas, picture);
        fit();
    }

    void unload()
    {
        if (m_animation != nullptr) {
            tvg_canvas_remove(m_canvas, nullptr);
            tvg_animation_del(m_animation);
            m_animation = nullptr;
        }
        m_drawn = -1;
    }

    void fit()
    {
        if (m_animation == nullptr || m_image.isNull()) {
            return;
        }
        const auto across = static_cast<uint32_t>(m_image.width());
        const auto down = static_cast<uint32_t>(m_image.height());
        // A 32-bit picture has no padding, so a line is as long as it is wide.
        tvg_swcanvas_set_target(m_canvas, reinterpret_cast<uint32_t*>(m_image.bits()), across, across, down, TVG_COLORSPACE_ARGB8888);
        tvg_picture_set_size(tvg_animation_get_picture(m_animation), static_cast<float>(across), static_cast<float>(down));
        m_drawn = -1;
    }

    QJsonObject m_art;
    QSizeF m_size;
    double m_rate;
    int m_last;
    Tvg_Canvas m_canvas = nullptr;
    Tvg_Animation m_animation = nullptr;
    Colors m_colors{};
    QImage m_image;
    int m_drawn = -1;
};

MovingDrawing::MovingDrawing(const QString& file, int width, QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    QFile source(file);
    if (file.startsWith(u":/") && source.open(QIODevice::ReadOnly)) {
        m_engine = std::make_unique<Engine>(QJsonDocument::fromJson(source.readAll()).object());
    }
    if (!isReadable()) {
        qWarning("MovingDrawing: %s is not a Lottie file built into the app", qPrintable(file));
        m_engine.reset();
        m_state = State::Resting;
        return;
    }
    const QSizeF size = m_engine->size();
    setFixedSize(scaled(width), scaled(qRound(width * size.height() / size.width())));
}

MovingDrawing::~MovingDrawing() = default;

bool MovingDrawing::isReadable() const
{
    return m_engine != nullptr && m_engine->isReadable();
}

void MovingDrawing::play()
{
    if (!isReadable()) {
        return;
    }
    m_tick.stop();
    m_state = State::Waiting;
    m_frame = 0;
    if (isVisible()) {
        start();
    }
}

void MovingDrawing::rest()
{
    if (m_state == State::Resting) {
        return;
    }
    m_tick.stop();
    m_state = State::Resting;
    m_frame = m_engine->last();
    update();
    Q_EMIT rested();
}

void MovingDrawing::start()
{
    if (internal::isWaitStill()) {
        rest();
        return;
    }
    m_state = State::Moving;
    m_since.invalidate();
    m_tick.start(kTickMs, Qt::PreciseTimer, this);
    update();
}

void MovingDrawing::paintEvent(QPaintEvent* /*event*/)
{
    if (!isReadable()) {
        return;
    }
    const QSize side = (QSizeF(size()) * devicePixelRatioF()).toSize();
    QPainter(this).drawImage(rect(), m_engine->picture(m_frame, side, tokens(this)));
    if (m_state == State::Moving && !m_since.isValid()) {
        m_since.start();
    }
}

void MovingDrawing::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    if (m_state == State::Waiting) {
        start();
    }
}

void MovingDrawing::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    if (m_state == State::Moving) {
        rest();
    }
}

void MovingDrawing::timerEvent(QTimerEvent* event)
{
    if (event->timerId() != m_tick.timerId()) {
        QWidget::timerEvent(event);
        return;
    }
    if (!m_since.isValid()) {
        return;
    }
    const int frame = m_engine->frameAt(m_since.elapsed());
    if (frame >= m_engine->last()) {
        rest();
    } else if (frame != m_frame) {
        m_frame = frame;
        update();
    }
}

} // namespace tk::ui
