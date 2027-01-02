// SPDX-License-Identifier: MIT
#include "tk/ui/ui.h"

#include <QApplication>
#include <QFile>
#include <QImage>
#include <QProxyStyle>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace tk::ui;

// A drawing that moves once: that it moves, that it ends, and that it is in the theme's colours.
class DrawingTest : public QObject
{
    Q_OBJECT

private:
    const QString m_file = u":/gallery/drawings/letter.json"_s;

    static bool shows(const QImage& image, const QColor& color)
    {
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                const QColor at = image.pixelColor(x, y);
                if (qAbs(at.red() - color.red()) <= 1 && qAbs(at.green() - color.green()) <= 1 && qAbs(at.blue() - color.blue()) <= 1) {
                    return true;
                }
            }
        }
        return false;
    }

    static QImage pictureOf(MovingDrawing& drawing) { return drawing.grab().toImage(); }

private Q_SLOTS:
    void initTestCase()
    {
        Config config;
        config.appName = u"Drawing"_s;
        tk::ui::init(*qApp, config);
        setTheme(Theme::Light);
    }

    void init() { setAnimationsOff(false); }

    void itMovesOnceAndRests()
    {
        MovingDrawing drawing(m_file, 120);
        QVERIFY(drawing.isReadable());
        QCOMPARE(drawing.size(), QSize(scaled(120), scaled(90)));
        QSignalSpy rested(&drawing, &MovingDrawing::rested);
        drawing.show();
        QVERIFY(QTest::qWaitForWindowExposed(&drawing));
        QVERIFY(!drawing.isResting());
        const QImage early = pictureOf(drawing);
        QTRY_COMPARE_WITH_TIMEOUT(rested.size(), 1, 4000);
        QVERIFY(drawing.isResting());
        const QImage last = pictureOf(drawing);
        QVERIFY(early != last);
        // Coming back to the page does not start it again.
        drawing.hide();
        drawing.show();
        QVERIFY(drawing.isResting());
        QCOMPARE(pictureOf(drawing), last);
        drawing.play();
        QVERIFY(!drawing.isResting());
        QTRY_COMPARE_WITH_TIMEOUT(rested.size(), 2, 4000);
        QCOMPARE(pictureOf(drawing), last);
    }

    void itStopsWhenHidden()
    {
        MovingDrawing drawing(m_file, 120);
        drawing.show();
        QVERIFY(!drawing.isResting());
        drawing.hide();
        QVERIFY(drawing.isResting());
        // Asked for while hidden, it waits until it is seen.
        drawing.play();
        QVERIFY(!drawing.isResting());
        QTest::qWait(50);
        QVERIFY(!drawing.isResting());
        drawing.show();
        QTRY_VERIFY_WITH_TIMEOUT(drawing.isResting(), 4000);
    }

    void itFollowsTheThemeAndTheAccentOfItsPlace()
    {
        setAnimationsOff(true);
        QWidget place;
        MovingDrawing drawing(m_file, 240, &place);
        place.show();
        QVERIFY(drawing.isResting());
        const QColor light = tokens().accent;
        QVERIFY(shows(pictureOf(drawing), light));
        QVERIFY(shows(pictureOf(drawing), tokens().success));
        setTheme(Theme::Dark);
        QCoreApplication::processEvents();
        QVERIFY(tokens().accent != light);
        QVERIFY(shows(pictureOf(drawing), tokens().accent));
        QVERIFY(!shows(pictureOf(drawing), light));
        Brand green;
        green.brand = QColor(0x0F7F5F);
        setScopedBrand(&place, green);
        QCoreApplication::processEvents();
        QVERIFY(tokens(&drawing).accent != tokens().accent);
        QVERIFY(shows(pictureOf(drawing), tokens(&drawing).accent));
        setTheme(Theme::Light);
    }

    void itIsSharpAfterTheTextSizeChanged()
    {
        setAnimationsOff(true);
        QWidget place;
        MovingDrawing drawing(m_file, 120, &place);
        place.show();
        const int before = drawing.width();
        setTextSize(1.5);
        QCoreApplication::processEvents();
        QCOMPARE_GT(drawing.width(), before);
        QCOMPARE(drawing.width(), scaled(120));
        QVERIFY(shows(pictureOf(drawing), tokens().accent));
        setTextSize(1.0);
    }

    void onlyFilesOfTheAppAreTaken()
    {
        const QTemporaryDir folder;
        const QString outside = folder.filePath(u"letter.json"_s);
        QVERIFY(QFile::copy(m_file, outside));
        for (const QString& file : {outside, u":/gallery/drawings/missing.json"_s}) {
            QTest::ignoreMessage(QtWarningMsg, qPrintable(u"MovingDrawing: %1 is not a Lottie file built into the app"_s.arg(file)));
            MovingDrawing drawing(file, 120);
            QVERIFY(!drawing.isReadable());
            drawing.show();
            drawing.play();
            drawing.rest();
            QVERIFY(drawing.isResting());
        }
    }

    void anEmptyAreaShowsItInPlaceOfItsIcon()
    {
        setAnimationsOff(true);
        EmptyState empty(u"users"_s, u"Nobody yet"_s, {});
        auto* drawing = new MovingDrawing(m_file, 128);
        empty.setDrawing(drawing);
        empty.resize(500, 400);
        empty.show();
        QVERIFY(drawing->isVisible());
        QCOMPARE_LT(drawing->geometry().bottom(), empty.titleLabel()->geometry().top());
        empty.setLoading(u"Reading the list..."_s);
        QVERIFY(!drawing->isVisible());
        empty.setLoading({});
        QVERIFY(drawing->isVisible());
    }

    // Last, as it leaves the desktop without animations.
    void itMovesWithTheDesktopsAnimationsOff()
    {
        class Instant : public QProxyStyle
        {
        public:
            using QProxyStyle::QProxyStyle;
            int styleHint(StyleHint hint, const QStyleOption* option, const QWidget* widget, QStyleHintReturn* returned) const override
            {
                return hint == SH_Widget_Animation_Duration ? 0 : QProxyStyle::styleHint(hint, option, widget, returned);
            }
        };
        QApplication::setStyle(new Instant(QApplication::style()));
        QCOMPARE(duration(100), 0);
        MovingDrawing moving(m_file, 120);
        moving.show();
        QVERIFY(!moving.isResting());
        setAnimationsOff(true);
        MovingDrawing still(m_file, 120);
        still.show();
        QVERIFY(still.isResting());
    }
};

QTEST_MAIN(DrawingTest)
#include "tst_drawing.moc"
