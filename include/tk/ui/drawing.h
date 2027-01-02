// SPDX-License-Identifier: MIT
#pragma once

// Only in builds with the CMake option KSTYLE_ANIMATIONS.

#include <QBasicTimer>
#include <QElapsedTimer>
#include <QString>
#include <QWidget>

#include <memory>

namespace tk::ui {

/// A drawing that moves once, for a second or two, and then rests on its last picture: for an
/// empty area, a first start, or work that is done. Never for work that goes on: that is what
/// BusyRing and ProgressLine are for.
///
/// The drawing is a Lottie file built into the app. A fill or stroke in it that is named after a
/// colour role ("accent", "panel", "outline", "success"...) is drawn in that colour of the theme
/// in use, and follows a theme switch and a scoped brand; one with another name keeps its own.
///
/// It moves the first time it is shown, whatever the desktop says about animations: it is short,
/// small and never repeats. Only setAnimationsOff (grabs and tests) has it rest from the start.
class MovingDrawing : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MovingDrawing)

public:
    /// `file` is a resource of the app (":/..."): any other path is refused, as the engine is not
    /// meant for files from outside. `width` is in px at the base text size; the height follows.
    explicit MovingDrawing(const QString& file, int width, QWidget* parent = nullptr);
    ~MovingDrawing() override;

    /// Moves once more from the start; while it is hidden, as soon as it is shown.
    void play();
    /// Goes to the last picture at once.
    void rest();
    [[nodiscard]] bool isResting() const { return m_state == State::Resting; }
    /// Whether the file could be read. Worth a test in the app, as nothing is drawn without it.
    [[nodiscard]] bool isReadable() const;

Q_SIGNALS:
    /// It came to rest.
    void rested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void timerEvent(QTimerEvent* event) override;

private:
    enum class State
    {
        Waiting, ///< moves when it is shown
        Moving,
        Resting,
    };
    class Engine;

    void start();

    std::unique_ptr<Engine> m_engine;
    State m_state = State::Waiting;
    QBasicTimer m_tick;
    QElapsedTimer m_since; ///< started by the first picture, so a slow start of the app skips nothing
    int m_frame = 0;
};

} // namespace tk::ui
