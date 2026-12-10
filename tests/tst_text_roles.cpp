// SPDX-License-Identifier: MIT
#include "tk/ui/style.h"

#include <QApplication>
#include <QLabel>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace tk::ui;

class TextRolesTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        Config config;
        config.brand = Brand{QColor(0x0F7F5F), {}, {}};
        config.appName = u"Test"_s;
        init(*qApp, config);
    }

    void scaleHasAFloorAndACap_data()
    {
        QTest::addColumn<double>("desktopPt");
        QTest::addColumn<double>("basePt");
        QTest::addColumn<double>("k");
        QTest::newRow("9 pt: the floor") << 9.0 << 10.0 << 1.0;
        QTest::newRow("10 pt") << 10.0 << 10.0 << 1.0;
        QTest::newRow("13 pt") << 13.0 << 13.0 << 1.3;
        QTest::newRow("20 pt: the cap") << 20.0 << 20.0 << 1.6;
    }

    void scaleHasAFloorAndACap()
    {
        QFETCH(double, desktopPt);
        QFETCH(double, basePt);
        QFETCH(double, k);
        const TextScale scale = textScaleFor(desktopPt);
        QCOMPARE(scale.basePt, basePt);
        QCOMPARE(scale.k, k);
    }

    void rolesAreRatiosOfTheBody_data()
    {
        QTest::addColumn<double>("desktopPt");
        QTest::addColumn<double>("display");
        QTest::addColumn<double>("title");
        QTest::addColumn<double>("heading");
        QTest::addColumn<double>("body");
        QTest::addColumn<double>("small");
        QTest::addColumn<double>("stageDisplay");
        QTest::addColumn<double>("stageTitle");
        QTest::newRow("9 pt") << 9.0 << 22.0 << 17.0 << 12.5 << 10.0 << 9.0 << 23.0 << 27.0;
        QTest::newRow("10 pt") << 10.0 << 22.0 << 17.0 << 12.5 << 10.0 << 9.0 << 23.0 << 27.0;
        QTest::newRow("13 pt") << 13.0 << 28.6 << 22.1 << 16.25 << 13.0 << 11.7 << 29.9 << 35.1;
        QTest::newRow("20 pt") << 20.0 << 44.0 << 34.0 << 25.0 << 20.0 << 18.0 << 46.0 << 54.0;
    }

    void rolesAreRatiosOfTheBody()
    {
        QFETCH(double, desktopPt);
        const double base = textScaleFor(desktopPt).basePt;
        const auto near = [](double a, double b) { return qAbs(a - b) < 0.001; };
        QFETCH(double, display);
        QFETCH(double, title);
        QFETCH(double, heading);
        QFETCH(double, body);
        QFETCH(double, small);
        QFETCH(double, stageDisplay);
        QFETCH(double, stageTitle);
        QVERIFY(near(rolePointSize(Role::Display, base, Mood::Refined), display));
        QVERIFY(near(rolePointSize(Role::Title, base, Mood::Refined), title));
        QVERIFY(near(rolePointSize(Role::Heading, base, Mood::Refined), heading));
        QVERIFY(near(rolePointSize(Role::Body, base, Mood::Refined), body));
        QVERIFY(near(rolePointSize(Role::BodyStrong, base, Mood::Refined), body));
        QVERIFY(near(rolePointSize(Role::Small, base, Mood::Refined), small));
        QVERIFY(near(rolePointSize(Role::Label, base, Mood::Refined), small));
        QVERIFY(near(rolePointSize(Role::Mono, base, Mood::Refined), small));
        QVERIFY(near(rolePointSize(Role::Display, base, Mood::Stage), stageDisplay));
        QVERIFY(near(rolePointSize(Role::Title, base, Mood::Stage), stageTitle));
        QVERIFY(near(rolePointSize(Role::Heading, base, Mood::Stage), heading));
    }

    void theDesktopFontDrivesEverything_data()
    {
        QTest::addColumn<double>("desktopPt");
        QTest::newRow("9 pt") << 9.0;
        QTest::newRow("10 pt") << 10.0;
        QTest::newRow("13 pt") << 13.0;
        QTest::newRow("20 pt") << 20.0;
    }

    void theDesktopFontDrivesEverything()
    {
        QFETCH(double, desktopPt);
        QLabel title;
        setRole(&title, Role::Title);
        QFont desktop = QApplication::font();
        const QString family = desktop.family();
        desktop.setPointSizeF(desktopPt);
        QApplication::setFont(desktop);
        QCoreApplication::processEvents();

        const TextScale want = textScaleFor(desktopPt);
        QCOMPARE(QApplication::font().pointSizeF(), want.basePt);
        QCOMPARE(textScale(), want.k);
        QCOMPARE(font(Role::Body).pointSizeF(), want.basePt);
        QVERIFY(font(Role::Body).pointSizeF() >= 10.0);
        QVERIFY(textScale() <= 1.6);
        QCOMPARE(font(Role::Body).family(), family);
        QCOMPARE(font(Role::Title).family(), family);
        QCOMPARE(size::control(), qRound(32 * want.k));
        QCOMPARE(size::row(), qRound(40 * want.k));
        QCOMPARE(gap::related(), qRound(8 * want.k));
        QCOMPARE(scaled(100), qRound(100 * want.k));
        QVERIFY(qAbs(title.font().pointSizeF() - (want.basePt * 1.7)) < 0.001);
        QVERIFY(font(Role::Small).pointSizeF() >= 9.0);
        QVERIFY(font(Role::BodyStrong).weight() > font(Role::Body).weight());
        if (desktopPt <= 10.0) {
            QCOMPARE(size::control(), 32);
            QCOMPARE(font(Role::Body).pointSizeF(), 10.0);
        }
        if (desktopPt >= 20.0) {
            QCOMPARE(size::control(), 51);
        }
    }

    void stageTitlesAreBold()
    {
        Config stage = config();
        stage.mood = Mood::Stage;
        setConfig(stage);
        QCOMPARE(font(Role::Title).weight(), QFont::Bold);
        QCOMPARE(font(Role::BodyStrong).weight(), QFont::Bold);
        stage.mood = Mood::Refined;
        setConfig(stage);
        QCOMPARE(font(Role::BodyStrong).weight(), QFont::DemiBold);
    }
};

QTEST_MAIN(TextRolesTest)
#include "tst_text_roles.moc"
