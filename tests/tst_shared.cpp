// SPDX-License-Identifier: MIT
#include "tk/ui/testing.h"
#include "tk/ui/ui.h"

#include <QApplication>
#include <QComboBox>
#include <QDragEnterEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace tk::ui;

Q_DECLARE_METATYPE(const QMimeData*)

// The sheets every app shares, and the window as a drop target.
class SharedTest : public QObject
{
    Q_OBJECT

private:
    QWidget* m_window = nullptr;

    static bool scrolls(const Sheet* sheet)
    {
        const auto areas = sheet->findChildren<QScrollArea*>();
        return std::any_of(areas.begin(), areas.end(), [](const QScrollArea* area) {
            return area->isVisibleTo(area->window()) && area->verticalScrollBar()->maximum() > 0;
        });
    }

    static QPushButton* named(const QWidget* in, const QString& text)
    {
        const auto all = in->findChildren<QPushButton*>();
        for (QPushButton* b : all) {
            if (b->text() == text) {
                return b;
            }
        }
        return nullptr;
    }

    static SettingsSheet* settings()
    {
        auto* sheet = new SettingsSheet;
        SettingsPage* general = sheet->addPage(u"settings"_s, u"General"_s);
        SettingsSection* start = general->addSection(u"Start"_s);
        start->addSwitch(u"Start with the computer"_s);
        start->addSwitch(u"Keep running in the tray when the window is closed"_s,
                         u"Reminders still arrive, and the window comes back from the tray icon."_s);
        SettingsSection* region = general->addSection(u"Language and region"_s);
        region->addFields({Field::combo(u"Language"_s, {u"English"_s}), Field::combo(u"Dates"_s, {u"12 Dec 2026"_s})});
        SettingsPage* backup = sheet->addPage(u"save"_s, u"Backup"_s);
        backup->addSection(u"Copies"_s)->addSwitch(u"Back up every night"_s);
        return sheet;
    }

private Q_SLOTS:
    void initTestCase()
    {
        Config config;
        config.appName = u"Shared"_s;
        init(*qApp, config);
        setTheme(Theme::Light);
        setAnimationsOff(true);
        qRegisterMetaType<const QMimeData*>("const QMimeData*");
        m_window = new QWidget;
        m_window->resize(scaled(1024), scaled(640));
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window));
    }

    void cleanupTestCase() { delete m_window; }

    void settingsFitsAndSaysChangesAreSaved()
    {
        SettingsSheet* sheet = settings();
        sheet->open(m_window);
        QTest::qWait(50);
        QCOMPARE(sheet->width(), scaled(720));
        QVERIFY2(!scrolls(sheet), "a short page must not scroll");
        QVERIFY(named(sheet, u"Close"_s) != nullptr);
        QVERIFY(named(sheet, u"Cancel"_s) == nullptr);
        const auto* line = sheet->findChild<StatusLine*>(u"footLine"_s);
        QVERIFY(line != nullptr);
        QCOMPARE(line->text(), u"Changes are saved as you make them."_s);
        QCOMPARE(testing::allFaults(m_window), QStringList());
        sheet->finish(false);
    }

    // The Appearance page changes the size at once, in the open sheet, and hands the choice
    // to the app to store.
    void appearanceSetsTheSizeOfTextAndControlsAtOnce()
    {
        QList<qreal> stored;
        QList<Theme> storedThemes;
        Config hooked = config();
        hooked.storeTextSize = [&stored](qreal size) { stored << size; };
        hooked.storeTheme = [&storedThemes](Theme theme) { storedThemes << theme; };
        setConfig(hooked);

        SettingsSheet* sheet = settings();
        sheet->addAppearancePage();
        sheet->open(m_window);
        sheet->setCurrentPage(sheet->pageCount() - 1);
        QTest::qWait(50);
        const auto boxes = sheet->findChildren<SegmentBox*>();
        QCOMPARE(boxes.size(), 2);
        SegmentBox* themes = boxes.at(0);
        SegmentBox* sizes = boxes.at(1);
        QCOMPARE(themes->accessibleName(), u"Theme"_s);
        QCOMPARE(sizes->accessibleName(), u"Size of text and controls"_s);
        QCOMPARE(sizes->accessibleDescription(), u"Makes everything in the app larger. 100% follows the desktop."_s);
        QCOMPARE(sizes->segment(0)->text(), u"100%"_s);
        QCOMPARE(sizes->segment(3)->text(), u"150%"_s);
        QCOMPARE(sizes->current(), 0);
        const qreal before = textScale();
        const int width = sheet->width();

        sizes->segment(2)->click();
        QTest::qWait(100);
        QCOMPARE(textSize(), 1.25);
        QVERIFY(qAbs(textScale() - (before * 1.25)) < 0.0001);
        QCOMPARE(stored, QList<qreal>({1.25}));
        QCOMPARE(sheet->width(), std::min(scaled(720), m_window->width() - (2 * pad::page())));
        QVERIFY(sheet->width() > width);
        QVERIFY2(testing::allFaults(m_window).isEmpty(), qPrintable(testing::allFaults(m_window).join(u'\n')));

        setTextSize(1.5);
        QTest::qWait(50);
        QCOMPARE(sizes->current(), 3);
        QCOMPARE(stored, QList<qreal>({1.25}));

        themes->segment(2)->click();
        QCOMPARE(theme(), Theme::Dark);
        QCOMPARE(storedThemes, QList<Theme>({Theme::Dark}));
        themes->segment(1)->click();

        sizes->segment(0)->click();
        QTest::qWait(100);
        QCOMPARE(textSize(), 1.0);
        QCOMPARE(textScale(), before);
        QCOMPARE(sheet->width(), width);
        QVERIFY2(testing::allFaults(m_window).isEmpty(), qPrintable(testing::allFaults(m_window).join(u'\n')));
        sheet->finish(false);
        setConfig(Config{config().brand, config().mood, config().appName, config().popupShadows, {}, {}});
    }

    void settingsSearchNarrowsPagesAndRows()
    {
        SettingsSheet* sheet = settings();
        sheet->open(m_window);
        QCOMPARE(sheet->currentPage(), 0);
        sheet->searchField()->setText(u"night"_s);
        QCOMPARE(sheet->currentPage(), 1);
        const auto switches = sheet->findChildren<Switch*>();
        int shown = 0;
        for (const Switch* toggle : switches) {
            shown += toggle->isVisibleTo(sheet) ? 1 : 0;
        }
        QCOMPARE(shown, 1);

        sheet->searchField()->setText(u"zebra"_s);
        const auto* none = sheet->findChild<EmptyState*>();
        QVERIFY(none != nullptr && none->isVisibleTo(sheet));
        QVERIFY(none->titleLabel()->text().contains(u"zebra"_s));
        QPushButton* clear = named(sheet, u"Clear search"_s);
        QVERIFY(clear != nullptr);
        clear->click();
        QVERIFY(sheet->searchField()->text().isEmpty());
        QVERIFY(!none->isVisibleTo(sheet));
        shown = 0;
        sheet->setCurrentPage(0);
        for (const Switch* toggle : switches) {
            shown += toggle->isVisibleTo(sheet) ? 1 : 0;
        }
        QCOMPARE(shown, 2);
        sheet->finish(false);
    }

    void settingsSearchFindsASectionByItsLabel()
    {
        SettingsSheet* sheet = settings();
        sheet->open(m_window);
        sheet->searchField()->setText(u"region"_s);
        QCOMPARE(sheet->currentPage(), 0);
        const auto combos = sheet->findChildren<QComboBox*>();
        QCOMPARE(combos.size(), 2);
        for (const QComboBox* combo : combos) {
            QVERIFY(combo->isVisibleTo(sheet));
        }
        const auto switches = sheet->findChildren<Switch*>();
        for (const Switch* toggle : switches) {
            QVERIFY(!toggle->isVisibleTo(sheet));
        }
        sheet->finish(false);
    }

    void whatsNewShowsThePickedVersion()
    {
        auto* sheet = new WhatsNewSheet({{u"2.4"_s, {{u"search"_s, u"Search finds amounts"_s, u"Type 1350."_s}}},
                                         {u"2.3"_s, {{u"printer"_s, u"Print several at once"_s, u"Select them."_s}}}});
        sheet->open(m_window);
        QTest::qWait(50);
        QCOMPARE(sheet->versionList()->count(), 2);
        QCOMPARE(sheet->versionList()->currentText(), u"Version 2.4"_s);
        QVERIFY(!sheet->versionList()->accessibleName().isEmpty());
        QVERIFY2(!scrolls(sheet), "a short list must not scroll");
        const auto has = [sheet](const QString& text) {
            const auto labels = sheet->findChildren<QLabel*>();
            return std::any_of(labels.begin(), labels.end(),
                               [&text](const QLabel* l) { return l->text() == text && !l->isHidden(); });
        };
        QVERIFY(has(u"Search finds amounts"_s));
        sheet->versionList()->setCurrentIndex(1);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QTest::qWait(50);
        QVERIFY2(!scrolls(sheet), "the sheet takes the height of the picked version");
        QVERIFY(has(u"Print several at once"_s));
        QVERIFY(!has(u"Search finds amounts"_s));
        QVERIFY(named(sheet, u"Close"_s) != nullptr);
        QVERIFY2(testing::allFaults(m_window).isEmpty(), qPrintable(testing::allFaults(m_window).join(u'\n')));
        sheet->finish(false);
    }

    void aboutTellsWhatWasAskedFor()
    {
        AboutInfo info;
        info.appName = u"Invoice Desk"_s;
        info.version = u"2.4.0"_s;
        info.mark = u"receipt"_s;
        info.links = {{u"external-link"_s, u"Product page"_s, QUrl(u"https://example.com/a"_s)}};
        info.moreApps = {{u"layers"_s, u"PDF Sumo"_s, u"Every PDF job, offline"_s, QUrl(u"https://example.com/b"_s)}};
        auto* sheet = new AboutSheet(info);
        sheet->open(m_window);
        QTest::qWait(50);
        QCOMPARE(sheet->width(), scaled(460));
        QVERIFY2(!scrolls(sheet), "About must not scroll in a roomy window");
        QSignalSpy news(sheet, &AboutSheet::whatsNewRequested);
        QSignalSpy report(sheet, &AboutSheet::reportRequested);
        QSignalSpy keys(sheet, &AboutSheet::shortcutsRequested);
        QSignalSpy links(sheet, &AboutSheet::linkActivated);
        const auto rows = sheet->findChildren<ListRow*>();
        QCOMPARE(rows.size(), 4);
        for (ListRow* row : rows) {
            QTest::mouseClick(row, Qt::LeftButton);
        }
        QCOMPARE(news.count(), 1);
        QCOMPARE(report.count(), 1);
        QCOMPARE(keys.count(), 1);
        QCOMPARE(links.count(), 1);
        QCOMPARE(links.first().first().toUrl(), QUrl(u"https://example.com/b"_s));
        named(sheet, u"Product page"_s)->click();
        QCOMPARE(links.count(), 2);
        QCOMPARE(testing::allFaults(m_window), QStringList());
        sheet->finish(false);
    }

    void reportHandsOverWordsAndDetails()
    {
        auto* sheet = new ReportSheet({{u"Invoice Desk 2.4.0"_s, u"KDE Plasma"_s}, u"nothing from your invoices"_s});
        sheet->open(m_window);
        QTest::qWait(50);
        QCOMPARE(sheet->width(), scaled(520));
        QVERIFY(sheet->textArea()->hasFocus());
        const auto* details = sheet->findChild<QLabel*>(u"reportDetails"_s);
        QVERIFY(details != nullptr);
        QCOMPARE(details->text(), u"Invoice Desk 2.4.0\nKDE Plasma"_s);
        QVERIFY(details->accessibleName().contains(u"nothing from your invoices"_s));
        sheet->textArea()->setPlainText(u"  It closed.  "_s);
        QSignalSpy asked(sheet, &ReportSheet::openPageRequested);
        named(sheet, u"Open the report page"_s)->click();
        QCOMPARE(asked.count(), 1);
        QCOMPARE(asked.first().first().toString(), u"It closed.\n\nInvoice Desk 2.4.0\nKDE Plasma"_s);
        QVERIFY(named(sheet, u"Copy details"_s) != nullptr);
        QVERIFY(named(sheet, u"Cancel"_s) != nullptr);
        QCOMPARE(testing::allFaults(m_window), QStringList());
        sheet->finish(false);
    }

    void reportDetailsNameTheAppFirst()
    {
        const QStringList lines = reportDetails(u"Invoice Desk 2.4.0"_s);
        QCOMPARE(lines.size(), 2);
        QVERIFY(lines.first().startsWith(u"Invoice Desk 2.4.0"_s));
        QVERIFY(lines.first().contains(u"Qt 6"_s));
    }

    void dropAreaShowsOnlyWhileFilesAreHeldOver()
    {
        QWidget window;
        window.resize(scaled(600), scaled(400));
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto* drop = new DropArea(&window, [](const QMimeData* data) {
            return data->hasUrls() ? DropVerdict{true, u"Drop to add 1 PDF"_s, {}}
                                   : DropVerdict{false, u"This cannot be added"_s, u"Only PDF files."_s};
        });
        QVERIFY(window.acceptDrops());
        QVERIFY(!drop->isVisible());
        QSignalSpy dropped(drop, &DropArea::dropped);
        QSignalSpy refused(drop, &DropArea::refused);

        QMimeData files;
        files.setUrls({QUrl::fromLocalFile(u"/tmp/a.pdf"_s)});
        const QPoint at(scaled(50), scaled(50));
        QDragEnterEvent enter(at, Qt::CopyAction, &files, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&window, &enter);
        QVERIFY(drop->isVisible());
        QVERIFY(enter.isAccepted());
        QCOMPARE(enter.dropAction(), Qt::CopyAction);
        QCOMPARE(drop->accessibleName(), u"Drop to add 1 PDF"_s);
        const int inset = scaled(12);
        QCOMPARE(drop->geometry(), window.rect().adjusted(inset, inset, -inset, -inset));
        QVERIFY(drop->testAttribute(Qt::WA_TransparentForMouseEvents));

        QDragLeaveEvent leave;
        QApplication::sendEvent(&window, &leave);
        QVERIFY(!drop->isVisible());
        QCOMPARE(dropped.count() + refused.count(), 0);

        QApplication::sendEvent(&window, &enter);
        QDropEvent let(at, Qt::CopyAction, &files, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&window, &let);
        QVERIFY(!drop->isVisible());
        QCOMPARE(dropped.count(), 1);

        QMimeData words;
        words.setText(u"hello"_s);
        QDragEnterEvent enterWords(at, Qt::CopyAction, &words, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&window, &enterWords);
        QVERIFY(drop->isVisible());
        QVERIFY(!drop->verdict().takes);
        QCOMPARE(enterWords.dropAction(), Qt::IgnoreAction);
        QCOMPARE(drop->accessibleName(), u"This cannot be added. Only PDF files."_s);
        QDropEvent letWords(at, Qt::CopyAction, &words, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&window, &letWords);
        QVERIFY(!drop->isVisible());
        QCOMPARE(refused.count(), 1);
        QCOMPARE(dropped.count(), 1);
    }
};

QTEST_MAIN(SharedTest)
#include "tst_shared.moc"
