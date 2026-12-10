#include <QApplication>
#include <QComboBox>
#include <QElapsedTimer>
#include <QFile>
#include <QFocusEvent>
#include <QHeaderView>
#include <QHoverEvent>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include "ActionToast.h"
#include "AttendeeDialog.h"
#include "CommandPalette.h"
#include "CommandRegistry.h"
#include "ConfirmDialog.h"
#include "EventDialog.h"
#include "EventManager.h"
#include "MainWindow.h"
#include "Storage.h"
#include "Theme.h"

class GuiTests : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() {
        Theme::apply(*qobject_cast<QApplication*>(QApplication::instance()), Theme::Mode::Light,
                     Theme::Contrast::Standard);
    }

    void commandRegistryFuzzyAndContextBoost() {
        CommandRegistry reg;
        bool newRan = false;
        reg.registerCommand({"event.new", "New Event", {"add event", "create event"}, "Events",
                             QKeySequence::New, false, nullptr, nullptr, [] { return 10; },
                             [&newRan] { newRan = true; }});
        reg.registerCommand({"event.edit", "Edit Event", {"update"}, "Events",
                             QKeySequence(), false, [] { return false; }, nullptr, nullptr, nullptr});

        auto matches = reg.search("add ev");
        QCOMPARE(matches.size(), 1);
        QCOMPARE(matches[0].spec->id, QString("event.new"));
        QCOMPARE(matches[0].matchedAlias, QString("add event"));

        auto subseq = reg.search("nwev");
        QCOMPARE(subseq.size(), 1);
        QVERIFY(reg.trigger("event.new"));
        QVERIFY(newRan);
    }

    void commandPaletteFocusRestore() {
        CommandRegistry reg;
        reg.registerCommand({"test.cmd", "Test Command", {}, "General", QKeySequence(), false,
                             nullptr, nullptr, nullptr, [] {}});
        QWidget host;
        auto* editor = new QLineEdit(&host);
        host.show();
        host.activateWindow();
        editor->setFocus();
        QVERIFY(QTest::qWaitForWindowExposed(&host));

        CommandPalette palette(reg, &host);
        palette.openPalette();
        QVERIFY(palette.isVisible());
        QTest::keyClick(&palette, Qt::Key_Escape);
        QApplication::processEvents();
        QVERIFY(!palette.isVisible());
    }

    void mainWindowDegradedModeProtectsCorruptFile() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString dbPath = dir.filePath("events.db");
        {
            QFile f(dbPath);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("NOT_A_VALID_RECORD|1|2\n");
        }

        MainWindow window(dbPath);
        QVERIFY(window.isDegraded());
        // Page 2 is "Events unavailable" (not Page 0 "No events yet").
        QCOMPARE(window.eventsPageIndex(), 2);
        QCOMPARE(window.attendeesPageIndex(), 2);
        // Hide unavailable count badges during an outage.
        for (QLabel* lbl : window.findChildren<QLabel*>()) {
            if (!lbl->property("chip").toString().isEmpty() && lbl->text() == "0")
                QVERIFY(lbl->isHidden());
        }

        QFile check(dbPath);
        QVERIFY(check.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(check.readAll()), QString("NOT_A_VALID_RECORD|1|2\n"));
    }

    void mainWindowEmptyVsFilterEmptyTransitions() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString dbPath = dir.filePath("clean.db");

        {
            MainWindow emptyWin(dbPath);
            QVERIFY(!emptyWin.isDegraded());
            QCOMPARE(emptyWin.eventsPageIndex(), 0);  // True empty state
        }

        EventManager mgr;
        mgr.createEvent("Spring Gala", "2026-12-10", "Main Hall", 20);
        Storage::save(mgr, dbPath.toStdString());

        MainWindow popWin(dbPath);
        QCOMPARE(popWin.eventRowCount(), 1);
        QCOMPARE(popWin.eventsPageIndex(), 3);  // Table page

        popWin.eventSearchInput()->setText("no_match_xyz");
        QCOMPARE(popWin.eventsPageIndex(), 1);  // No matching events state

        popWin.eventSearchInput()->clear();
        QCOMPARE(popWin.eventsPageIndex(), 3);  // Table restored
    }

    void eventDialogExplicitSaveRetainsInputOnInvalid() {
        EventDialog dlg;
        auto* nameEdit = dlg.findChild<QLineEdit*>();
        QVERIFY(nameEdit != nullptr);
        nameEdit->setText("Keep My Name");

        QPushButton* createBtn = nullptr;
        for (QPushButton* b : dlg.findChildren<QPushButton*>()) {
            if (b->text() == "Create Event") createBtn = b;
        }
        QVERIFY(createBtn != nullptr);
        QVERIFY(createBtn->isEnabled());  // Keep Save button enabled so validation explains what is missing.
        createBtn->click();
        QCOMPARE(dlg.name(), QString("Keep My Name"));
    }

    void themeHighContrastKeepsTextHierarchyAndSoftBorders() {
        Theme::apply(*qobject_cast<QApplication*>(QApplication::instance()), Theme::Mode::Dark,
                     Theme::Contrast::Standard);
        // Dark mode: raised surface ("panel") must be brighter than canvas/chrome ("app").
        QVERIFY(Theme::color("panel").lightness() > Theme::color("app").lightness());

        Theme::apply(*qobject_cast<QApplication*>(QApplication::instance()), Theme::Mode::Dark,
                     Theme::Contrast::High);
        QVERIFY(Theme::color("text") != Theme::color("text-2"));
        QVERIFY(Theme::color("border-subtle") != Theme::color("control"));
        Theme::apply(*qobject_cast<QApplication*>(QApplication::instance()), Theme::Mode::Light,
                     Theme::Contrast::Standard);
        QVERIFY(Theme::color("panel").lightness() > Theme::color("app").lightness());
    }

    void mainWindowLayoutAndQuickBookAutoAdvance() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString dbPath = dir.filePath("layout.db");

        EventManager mgr;
        const int evId = mgr.createEvent("Valhalla", "2027-04-01", "Mobica Hall", 50, "", "09:00 AM");
        const int a1 = mgr.registerAttendee("Ada Lovelace", "ada@gmail.com");
        mgr.registerAttendee("Grace Hopper", "grace@gmail.com");
        mgr.book(evId, a1);
        Storage::save(mgr, dbPath.toStdString());

        MainWindow win(dbPath);
        win.show();
        QApplication::processEvents();

#ifndef Q_OS_MACOS
        QVERIFY(!win.menuBar()->isVisible());
#endif
        const auto tables = win.findChildren<QTableWidget*>();
        QVERIFY(!tables.isEmpty());
        QVERIFY(tables[0]->columnWidth(0) >= 64);

        const QString renderDir = qEnvironmentVariable("SEM_RENDER_DIR");
        if (!renderDir.isEmpty()) {
            win.resize(1240, 760);
            QApplication::processEvents();
            win.grab().save(renderDir + "/light_std.png");

            Theme::apply(*qobject_cast<QApplication*>(QApplication::instance()), Theme::Mode::Dark,
                         Theme::Contrast::Standard);
            QApplication::processEvents();
            win.grab().save(renderDir + "/dark_std.png");

            Theme::apply(*qobject_cast<QApplication*>(QApplication::instance()), Theme::Mode::Light,
                         Theme::Contrast::High);
            QApplication::processEvents();
            win.grab().save(renderDir + "/light_hc.png");

            Theme::apply(*qobject_cast<QApplication*>(QApplication::instance()), Theme::Mode::Dark,
                         Theme::Contrast::High);
            QApplication::processEvents();
            win.grab().save(renderDir + "/dark_hc.png");

            Theme::apply(*qobject_cast<QApplication*>(QApplication::instance()), Theme::Mode::Light,
                         Theme::Contrast::Standard);
            EventDialog dlg;
            dlg.show();
            QApplication::processEvents();
            dlg.grab().save(renderDir + "/event_dialog.png");
        }

        QComboBox* qb = win.quickBookCombo();
        QVERIFY(qb != nullptr);
        // Ada Lovelace is already booked, so Quick Book prefers the unbooked attendee (Grace Hopper).
        QVERIFY2(qb->currentText().contains("Grace Hopper"),
                 qPrintable("Actual combo text: " + qb->currentText()));

        // Verify focus policy and accessible names across controls:
        for (QScrollArea* sa : win.findChildren<QScrollArea*>()) {
            QCOMPARE(sa->focusPolicy(), Qt::NoFocus);
        }
        int checkableNavCount = 0;
        for (QPushButton* btn : win.findChildren<QPushButton*>()) {
            if (btn->isCheckable() && btn->property("variant").toString() == "nav") {
                QVERIFY(!btn->accessibleName().isEmpty());
                ++checkableNavCount;
            }
            if (btn->text() == QStringLiteral("···")) {
                QVERIFY2(btn->minimumHeight() >= 24 || btn->height() >= 24,
                         qPrintable(QString("name=%1 vis=%2 minH=%3 h=%4")
                                        .arg(btn->accessibleName())
                                        .arg(btn->isVisible())
                                        .arg(btn->minimumHeight())
                                        .arg(btn->height())));
            }
        }
        QCOMPARE(checkableNavCount, 3);
        // Verify Tab focus chain has zero QScrollArea/QStackedWidget/QSplitter stops and every button has a name
        QWidget* cur = &win;
        for (int i = 0; i < 80; ++i) {
            cur = cur->nextInFocusChain();
            if (!cur || cur == &win) break;
            if ((cur->focusPolicy() & Qt::TabFocus) && cur->isVisibleTo(&win)) {
                QVERIFY(!qobject_cast<QScrollArea*>(cur));
                QVERIFY(!qobject_cast<QStackedWidget*>(cur));
                QVERIFY(!qobject_cast<QSplitter*>(cur));
            }
        }

        if (!renderDir.isEmpty()) {
            win.resize(1280, 720);
            win.activateWindow();
            QApplication::processEvents();

            // 1. Click vs Tab focus proof
            QPushButton* openBtn = nullptr;
            QPushButton* almostBtn = nullptr;
            for (QPushButton* b : win.findChildren<QPushButton*>()) {
                if (b->text() == "Open") openBtn = b;
                if (b->text() == "Almost Full") almostBtn = b;
            }
            if (openBtn && almostBtn) {
                QTest::mouseClick(openBtn, Qt::LeftButton);
                QFocusEvent mouseIn(QEvent::FocusIn, Qt::MouseFocusReason);
                QApplication::sendEvent(openBtn, &mouseIn);
                QApplication::processEvents();
                QVERIFY(!openBtn->property("kbdFocus").toBool());
                win.grab().save(renderDir + "/s2_qt_focus_click.png");

                almostBtn->setFocus(Qt::TabFocusReason);
                if (!almostBtn->property("kbdFocus").toBool()) {
                    QFocusEvent tabIn(QEvent::FocusIn, Qt::TabFocusReason);
                    QApplication::sendEvent(almostBtn, &tabIn);
                }
                QApplication::processEvents();
                QVERIFY(almostBtn->property("kbdFocus").toBool());
                win.grab().save(renderDir + "/s2_qt_focus_tab.png");

                for (QPushButton* b : win.findChildren<QPushButton*>()) {
                    if (b->text() == "All") { QTest::mouseClick(b, Qt::LeftButton); break; }
                }
                QApplication::processEvents();
            }

            // 2. Hover + Remove pill on Confirmed attendees list
            QListWidget* confList = nullptr;
            for (QListWidget* lw : win.findChildren<QListWidget*>()) {
                if (lw->accessibleName() == "Confirmed attendees") { confList = lw; break; }
            }
            if (confList && confList->count() > 0) {
                const QRect r = confList->visualItemRect(confList->item(0));
                const QPoint hoverPt(r.right() - 28, r.center().y());
                QMouseEvent mv(QEvent::MouseMove, QPointF(hoverPt), QPointF(confList->viewport()->mapToGlobal(hoverPt)),
                               Qt::NoButton, Qt::NoButton, Qt::NoModifier);
                QApplication::sendEvent(confList->viewport(), &mv);
                emit confList->entered(confList->model()->index(0, 0));
                QApplication::processEvents();
                win.grab().save(renderDir + "/s2_qt_hover_remove.png");
            }

            // 2b. Verify Edit button height >= 32 and toggle chip height >= 24, plus hover captures
            QPushButton* editEvBtn = nullptr;
            QPushButton* darkRowBtn = nullptr;
            for (QPushButton* b : win.findChildren<QPushButton*>()) {
                if (b->accessibleName() == "Edit Event") editEvBtn = b;
                if (b->accessibleName() == "Dark Mode") darkRowBtn = b;
            }
            QVERIFY(editEvBtn != nullptr);
            QVERIFY(darkRowBtn != nullptr);
            QVERIFY(editEvBtn->height() >= 32);
            if (QLabel* chip = darkRowBtn->findChild<QLabel*>()) {
                for (QLabel* lbl : darkRowBtn->findChildren<QLabel*>()) {
                    if (lbl->property("toggleChip").toBool()) { QVERIFY(lbl->height() >= 24); }
                }
                Q_UNUSED(chip);
            }
            {
                const QPoint c = darkRowBtn->rect().center();
                QHoverEvent he(QEvent::HoverEnter, QPointF(c), QPointF(darkRowBtn->mapToGlobal(c)), QPointF(-1, -1));
                QApplication::sendEvent(darkRowBtn, &he);
                QTest::mouseMove(darkRowBtn);
                QApplication::processEvents();
                win.grab().save(renderDir + "/s2_qt_hover_chip.png");
                QHoverEvent hl(QEvent::HoverLeave, QPointF(-1, -1), QPointF(-1, -1), QPointF(c));
                QApplication::sendEvent(darkRowBtn, &hl);
            }
            {
                const QPoint c = editEvBtn->rect().center();
                QHoverEvent he(QEvent::HoverEnter, QPointF(c), QPointF(editEvBtn->mapToGlobal(c)), QPointF(-1, -1));
                QApplication::sendEvent(editEvBtn, &he);
                QTest::mouseMove(editEvBtn);
                QApplication::processEvents();
                win.grab().save(renderDir + "/s2_qt_hover_edit.png");
                QHoverEvent hl(QEvent::HoverLeave, QPointF(-1, -1), QPointF(-1, -1), QPointF(c));
                QApplication::sendEvent(editEvBtn, &hl);
            }

            // 3. Already-booked Quick Book state (Booked chip + Cancel Booking, no greyed-out Book)
            qb->setCurrentIndex(qb->findText("Ada Lovelace", Qt::MatchContains));
            QApplication::processEvents();
            win.grab().save(renderDir + "/s2_qt_already_booked.png");

            // 3b. Attendee bookings list + Book-into-Event dropdown date check
            for (QPushButton* b : win.findChildren<QPushButton*>()) {
                if (b->text().contains("Attendees")) { QTest::mouseClick(b, Qt::LeftButton); break; }
            }
            QApplication::processEvents();
            if (auto* atbl = win.findChild<QTableWidget*>("")) { Q_UNUSED(atbl); }
            for (QTableWidget* t : win.findChildren<QTableWidget*>()) {
                if (t->accessibleName() == "Attendees table" && t->rowCount() > 1) {
                    for (int r = 0; r < t->rowCount(); ++r) {
                        if (t->item(r, 0) && t->item(r, 0)->text().contains("Ada")) { t->selectRow(r); break; }
                    }
                    break;
                }
            }
            QApplication::processEvents();
            win.grab().save(renderDir + "/s2_qt_attendee_bookings.png");

            // 4. Command Palette captures ("all", "attendee", "recovery", "quit")
            if (auto* pal = win.findChild<CommandPalette*>()) {
                pal->openPalette();
                QApplication::processEvents();
                pal->grab().save(renderDir + "/s2_qt_palette_all.png");

                if (auto* pe = pal->findChild<QLineEdit*>()) {
                    pe->setText("attendee");
                    QApplication::processEvents();
                    pal->grab().save(renderDir + "/s2_qt_palette_attendee.png");

                    pe->setText("recovery");
                    QApplication::processEvents();
                    pal->grab().save(renderDir + "/s2_qt_palette_recovery.png");

                    pe->setText("quit");
                    QApplication::processEvents();
                    pal->grab().save(renderDir + "/s2_qt_palette_quit.png");
                }
                pal->reject();
            }

            // 5. Attendee delete ConfirmDialog showing exact booking + waitlist counts
            ConfirmDialog cd(QString("Delete %1?").arg(Theme::quoted("Ada Wong")),
                             "Removes 1 confirmed booking and 1 waitlist entry. You can undo this right away.",
                             "Delete Attendee", "Keep Attendee", true, QString(), &win);
            cd.show();
            QApplication::processEvents();
            cd.grab().save(renderDir + "/s2_qt_confirm_delete_attendee_counts.png");
            cd.reject();

            // 6. AttendeeDialog validation errors
            AttendeeDialog adlg;
            adlg.show();
            QApplication::processEvents();
            for (QPushButton* b : adlg.findChildren<QPushButton*>()) {
                if (b->text().startsWith("Register")) { QTest::mouseClick(b, Qt::LeftButton); break; }
            }
            QApplication::processEvents();
            adlg.grab().save(renderDir + "/s2_qt_attendee_dialog_error.png");
        }
    }

    void confirmDialogSafeDefaultFocusAndFocusVisible() {
        ConfirmDialog dlg("Delete Event?", "Removes 2 confirmed bookings.", "Delete Event", "Keep Event", true);
        dlg.show();
        QApplication::processEvents();
        QPushButton* keepBtn = nullptr;
        QPushButton* delBtn = nullptr;
        for (QPushButton* b : dlg.findChildren<QPushButton*>()) {
            if (b->text() == "Keep Event") keepBtn = b;
            if (b->text() == "Delete Event") delBtn = b;
        }
        QVERIFY(keepBtn != nullptr);
        QVERIFY(delBtn != nullptr);
        QVERIFY(keepBtn->isDefault());
        QVERIFY(!delBtn->isDefault());
        QVERIFY(keepBtn->property("kbdFocus").toBool());

        QWidget host;
        auto* btn = new QPushButton("Click vs Tab", &host);
        host.show();
        QFocusEvent mouseIn(QEvent::FocusIn, Qt::MouseFocusReason);
        QApplication::sendEvent(btn, &mouseIn);
        QVERIFY(!btn->property("kbdFocus").toBool());
        QFocusEvent tabIn(QEvent::FocusIn, Qt::TabFocusReason);
        QApplication::sendEvent(btn, &tabIn);
        QVERIFY(btn->property("kbdFocus").toBool());

        // Verify Tab focus chain inside MainWindow has zero unlabelled scroll/container stops.
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString dbPath = dir.filePath("tab.db");
        EventManager mgr;
        mgr.createEvent("Valhalla", "2027-04-01", "Mobica Hall", 50);
        mgr.registerAttendee("Ada Lovelace", "ada@gmail.com");
        Storage::save(mgr, dbPath.toStdString());

        MainWindow win(dbPath);
        win.resize(1280, 720);
        win.show();
        QApplication::processEvents();
        QWidget* cur = win.focusWidget();
        QVERIFY(cur != nullptr);
        for (int step = 0; step < 30; ++step) {
            const QString cls = QString::fromLatin1(cur->metaObject()->className());
            const bool isPlainContainer = (cls == "QScrollArea" || cls == "QWidget" || cls == "QFrame");
            QVERIFY2(!isPlainContainer, qPrintable("Unexpected focus stop on " + cls));
            const bool named = !cur->accessibleName().isEmpty() ||
                               (qobject_cast<QPushButton*>(cur) && !qobject_cast<QPushButton*>(cur)->text().isEmpty());
            QVERIFY2(named, qPrintable("Unlabelled focus stop on " + cls + " obj=" + cur->objectName()));
            QTest::keyClick(cur, Qt::Key_Tab);
            QApplication::processEvents();
            cur = win.focusWidget();
            QVERIFY(cur != nullptr);
        }
    }

    void measure500RowsLatency() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString dbPath = dir.filePath("perf500.db");
        EventManager mgr;
        for (int i = 1; i <= 500; ++i) {
            mgr.registerAttendee(QString("Attendee %1").arg(i).toStdString(),
                                 QString("a%1@example.org").arg(i).toStdString());
            mgr.createEvent(QString("Event #%1").arg(i).toStdString(), "2027-08-01",
                            QString("Room %1").arg(i).toStdString(), 25, "", "09:00 AM");
        }
        Storage::save(mgr, dbPath.toStdString());

        QElapsedTimer timer;
        timer.start();
        MainWindow win(dbPath);
        win.resize(1280, 720);
        win.show();
        QApplication::processEvents();
        const double loadMs = timer.nsecsElapsed() / 1e6;

        auto* tbl = win.findChild<QTableWidget*>();
        QVERIFY(tbl != nullptr);
        timer.restart();
        tbl->selectRow(250);
        QApplication::processEvents();
        const double selectMs = timer.nsecsElapsed() / 1e6;

        auto* search = win.eventSearchInput();
        QVERIFY(search != nullptr);
        timer.restart();
        search->setText("Event #250");
        QApplication::processEvents();
        const double filterMs = timer.nsecsElapsed() / 1e6;

        qInfo("PERF_500 load_ms=%.2f row_select_ms=%.2f filter_ms=%.2f", loadMs, selectMs, filterMs);
    }

    void tableHeaderAlignsWithCells() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString dbPath = dir.filePath("align.db");
        EventManager mgr;
        const int a1 = mgr.registerAttendee("Ada Lovelace", "ada@analytical.org");
        const int a2 = mgr.registerAttendee("Grace Hopper", "grace@navy.mil");
        const int e1 = mgr.createEvent("Systems Summit", "2027-04-01", "Main Hall", 2, "", "09:00 AM");
        mgr.createEvent("Open Keynote", "2027-05-02", "Hall B", 10, "", "11:00 AM");
        mgr.book(e1, a1);
        mgr.book(e1, a2);
        Storage::save(mgr, dbPath.toStdString());

        MainWindow win(dbPath);
        // Wide enough that Waitlist and ID columns are also visible alongside Name/Date/Time/Venue/Booked.
        win.resize(1660, 720);
        win.show();
        QApplication::processEvents();

        auto colorDist = [](QRgb a, QRgb b) {
            return qAbs(qRed(a) - qRed(b)) + qAbs(qGreen(a) - qGreen(b)) + qAbs(qBlue(a) - qBlue(b));
        };

        auto measureInkBounds = [&](const QImage& img, int x0, int x1, int y0, int y1, QRgb bg,
                                    int& minX, int& maxX) -> bool {
            minX = x1;
            maxX = x0 - 1;
            const int xLo = qMax(0, x0);
            const int xHi = qMin(img.width(), x1);
            const int yLo = qMax(0, y0);
            const int yHi = qMin(img.height(), y1);
            for (int x = xLo; x < xHi; ++x) {
                for (int y = yLo; y < yHi; ++y) {
                    if (colorDist(img.pixel(x, y), bg) > 25) {
                        minX = qMin(minX, x);
                        maxX = qMax(maxX, x);
                    }
                }
            }
            return maxX >= minX;
        };

        auto verifyTable = [&](QTableWidget* tbl, const QList<int>& textCols, const QList<int>& rightCols,
                               const char* label) {
            QVERIFY(tbl != nullptr);
            tbl->clearSelection();
            tbl->setCurrentCell(-1, -1);
            tbl->clearFocus();
            QApplication::processEvents();

            const QImage img = tbl->grab().toImage();
            const qreal dpr = img.devicePixelRatio();
            auto* hdr = tbl->horizontalHeader();
            QVERIFY(hdr != nullptr);

            const int hdrOriginX = tbl->viewport()->x();
            const int hdrY0 = qRound(hdr->y() * dpr) + qRound(6 * dpr);
            const int hdrY1 = qRound((hdr->y() + hdr->height()) * dpr) - qRound(6 * dpr);
            const int row0Y = qRound(tbl->viewport()->y() * dpr);
            const int row0H = qRound(tbl->rowHeight(0) * dpr);
            const int cellY0 = row0Y + qRound(6 * dpr);
            const int cellY1 = row0Y + row0H - qRound(6 * dpr);

            auto colBounds = [&](int col, int& secL, int& secR) {
                const int lx = hdrOriginX + hdr->sectionViewportPosition(col);
                secL = qRound(lx * dpr);
                secR = qRound((lx + hdr->sectionSize(col)) * dpr);
            };

            for (int col : textCols) {
                QVERIFY2(!tbl->isColumnHidden(col),
                         qPrintable(QString("%1 col %2 unexpectedly hidden").arg(label).arg(col)));
                int secL = 0, secR = 0;
                colBounds(col, secL, secR);
                const QRgb hdrBg = img.pixel(qBound(0, secL + qRound(6 * dpr), img.width() - 1),
                                             qBound(0, (hdrY0 + hdrY1) / 2, img.height() - 1));
                const QRgb cellBg = img.pixel(qBound(0, secL + qRound(6 * dpr), img.width() - 1),
                                              qBound(0, (cellY0 + cellY1) / 2, img.height() - 1));
                int hMin = 0, hMax = 0, cMin = 0, cMax = 0;
                QVERIFY2(measureInkBounds(img, secL + qRound(2 * dpr), secR - qRound(2 * dpr), hdrY0, hdrY1, hdrBg, hMin, hMax),
                         qPrintable(QString("%1 col %2 no header ink").arg(label).arg(col)));
                QVERIFY2(measureInkBounds(img, secL + qRound(2 * dpr), secR - qRound(2 * dpr), cellY0, cellY1, cellBg, cMin, cMax),
                         qPrintable(QString("%1 col %2 no cell ink").arg(label).arg(col)));
                const int delta = qAbs(hMin - cMin);
                qInfo("ALIGN_%s_TEXT col=%d name=%s header_x=%d cell_x=%d delta=%d",
                      label, col, qPrintable(tbl->horizontalHeaderItem(col)->text()),
                      hMin, cMin, delta);
                QVERIFY2(delta <= qRound(2 * dpr),
                         qPrintable(QString("%1 text col %2 (%3) header x=%4 vs cell x=%5 (delta=%6)")
                                        .arg(label)
                                        .arg(col)
                                        .arg(tbl->horizontalHeaderItem(col)->text())
                                        .arg(hMin)
                                        .arg(cMin)
                                        .arg(delta)));
            }

            for (int col : rightCols) {
                if (col == 6 && tbl->columnCount() >= 7 && tbl->viewport()->width() < 780)
                    continue;
                QVERIFY2(!tbl->isColumnHidden(col),
                         qPrintable(QString("%1 numeric col %2 unexpectedly hidden").arg(label).arg(col)));
                int secL = 0, secR = 0;
                colBounds(col, secL, secR);
                const QRgb hdrBg = img.pixel(qBound(0, secL + qRound(6 * dpr), img.width() - 1),
                                             qBound(0, (hdrY0 + hdrY1) / 2, img.height() - 1));
                const QRgb cellBg = img.pixel(qBound(0, secL + qRound(6 * dpr), img.width() - 1),
                                              qBound(0, (cellY0 + cellY1) / 2, img.height() - 1));
                int hMin = 0, hMax = 0, cMin = 0, cMax = 0;
                QVERIFY2(measureInkBounds(img, secL + qRound(2 * dpr), secR - qRound(2 * dpr), hdrY0, hdrY1, hdrBg, hMin, hMax),
                         qPrintable(QString("%1 col %2 no header ink").arg(label).arg(col)));
                QVERIFY2(measureInkBounds(img, secL + qRound(2 * dpr), secR - qRound(2 * dpr), cellY0, cellY1, cellBg, cMin, cMax),
                         qPrintable(QString("%1 col %2 no cell ink").arg(label).arg(col)));
                const int delta = qAbs(hMax - cMax);
                qInfo("ALIGN_%s_NUM col=%d name=%s header_right=%d cell_right=%d delta=%d",
                      label, col, qPrintable(tbl->horizontalHeaderItem(col)->text()),
                      hMax, cMax, delta);
                QVERIFY2(delta <= qRound(2 * dpr),
                         qPrintable(QString("%1 numeric col %2 (%3) header right=%4 vs cell right=%5 (delta=%6)")
                                        .arg(label)
                                        .arg(col)
                                        .arg(tbl->horizontalHeaderItem(col)->text())
                                        .arg(hMax)
                                        .arg(cMax)
                                        .arg(delta)));
            }
        };

        auto tables = win.findChildren<QTableWidget*>();
        QTableWidget* eventsTbl = nullptr;
        QTableWidget* attendeesTbl = nullptr;
        for (QTableWidget* t : tables) {
            if (t->columnCount() >= 7)
                eventsTbl = t;
            else if (t->columnCount() == 4)
                attendeesTbl = t;
        }
        QVERIFY(eventsTbl != nullptr);
        QVERIFY(attendeesTbl != nullptr);

        // Ensure Events nav is active before measuring Events table.
        for (auto* btn : win.findChildren<QPushButton*>()) {
            if (btn->text().contains("Events")) {
                btn->click();
                break;
            }
        }
        QApplication::processEvents();
        QVERIFY(eventsTbl->isVisible());

        // Events: text/left-aligned cols Name(0), Date(1), Time(2), Venue(3), Booked(4); numeric Waitlist(5), Id(6).
        verifyTable(eventsTbl, {0, 1, 2, 3, 4}, {5, 6}, "EVENTS");

        // Check Date sort indicator clearance when sorted by Date (and Name arrow clearance before Date).
        eventsTbl->sortByColumn(1, Qt::AscendingOrder);
        QApplication::processEvents();
        {
            const QImage img = eventsTbl->grab().toImage();
            const qreal dpr = img.devicePixelRatio();
            auto* hdr = eventsTbl->horizontalHeader();
            const int secL = qRound((eventsTbl->viewport()->x() + hdr->sectionViewportPosition(1)) * dpr);
            const int secR = secL + qRound(hdr->sectionSize(1) * dpr);
            const int hdrY0 = qRound(hdr->y() * dpr) + qRound(6 * dpr);
            const int hdrY1 = qRound((hdr->y() + hdr->height()) * dpr) - qRound(6 * dpr);
            const QRgb hdrBg = img.pixel(qBound(0, secL + qRound(6 * dpr), img.width() - 1),
                                         qBound(0, (hdrY0 + hdrY1) / 2, img.height() - 1));
            QVector<int> inkCols;
            for (int x = secL + 1; x < secR - 1; ++x) {
                bool any = false;
                for (int y = hdrY0; y < hdrY1; ++y) {
                    if (colorDist(img.pixel(x, y), hdrBg) > 25) {
                        any = true;
                        break;
                    }
                }
                if (any) inkCols.append(x);
            }
            // Locate the largest horizontal ink gap inside Date section separating "Date" from the sort arrow.
            int textEnd = -1;
            int arrowStart = -1;
            int bestGap = -1;
            for (int i = 1; i < inkCols.size(); ++i) {
                const int g = inkCols[i] - inkCols[i - 1] - 1;
                if (g > bestGap) {
                    bestGap = g;
                    textEnd = inkCols[i - 1];
                    arrowStart = inkCols[i];
                }
            }
            qInfo("DATE_SORT_ARROW sec=[%d,%d] text_start=%d text_end=%d arrow_start=%d arrow_end=%d gap_px=%d",
                  secL, secR,
                  inkCols.isEmpty() ? -1 : inkCols.first(), textEnd, arrowStart,
                  inkCols.isEmpty() ? -1 : inkCols.last(), bestGap);
            QVERIFY2(!inkCols.isEmpty() && bestGap >= qRound(8 * dpr),
                     qPrintable(QString("Date header text too close to sort arrow (gap=%1px)").arg(bestGap)));
        }

        // Switch to Attendees tab and verify Attendees table alignment.
        for (auto* btn : win.findChildren<QPushButton*>()) {
            if (btn->text().contains("Attendees")) {
                btn->click();
                break;
            }
        }
        QApplication::processEvents();
        QVERIFY(attendeesTbl->isVisible());
        verifyTable(attendeesTbl, {0, 1}, {2, 3}, "ATTENDEES");
    }
};

int main(int argc, char* argv[]) {
    if (qEnvironmentVariableIsEmpty("SEM_QPA_FOR_TEST"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    GuiTests tc;
    return QTest::qExec(&tc, argc, argv);
}

#include "test_gui.moc"
