// End-to-end regression test against the binaries extracted from the Fedora RPMs.
#include "core/annotations.h"
#include "core/page.h"
#include "part/pageview.h"
#include "part/part.h"

#include <KActionCollection>
#include <KSelectAction>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollBar>
#include <QTest>
#include <QTimer>
#include <QWheelEvent>

namespace Okular
{
class PartTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void roundTrip();
    void restart();
    void middleButtonScroll_data();
    void middleButtonScroll();

private:
    static void sendMouse(QWidget *widget, QEvent::Type type, QPoint point, Qt::MouseButton button, Qt::MouseButtons buttons);
    static double inkCoverage(const QImage &image, const QPoint &point);
    static void showPdf(Part &part, const QString &filename);
};

void PartTest::sendMouse(QWidget *widget, QEvent::Type type, QPoint point, Qt::MouseButton button, Qt::MouseButtons buttons)
{
    QMouseEvent event(type, point, widget->mapToGlobal(point), button, buttons, Qt::NoModifier);
    QCoreApplication::sendEvent(widget, &event);
}

double PartTest::inkCoverage(const QImage &image, const QPoint &point)
{
    // Integrate the green stroke's red-channel coverage over several columns.
    double coverage = 0.0;
    for (int x = point.x() - 5; x <= point.x() + 5; ++x) {
        for (int y = point.y() - 8; y <= point.y() + 8; ++y) {
            coverage += (255 - qRed(image.pixel(x, y))) / 255.0;
        }
    }
    return coverage / 11.0;
}

void PartTest::showPdf(Part &part, const QString &filename)
{
    part.widget()->resize(1024, 768);
    part.widget()->show();
    QVERIFY(QTest::qWaitForWindowExposed(part.widget()));
    QVERIFY(part.openUrl(QUrl::fromLocalFile(filename)));
    QTest::qWait(250);
}

void PartTest::roundTrip()
{
    const QString outputDir = qEnvironmentVariable("OKULAR_INK_TEST_OUTPUT");
    const QString savedPdf = outputDir + QStringLiteral("/ink-widths.pdf");
    Part part(nullptr, {});
    showPdf(part, outputDir + QStringLiteral("/blank.pdf"));
    auto *freehand = part.actionCollection()->action(QStringLiteral("annotation_freehand_line"));
    auto *widthMenu = qobject_cast<KSelectAction *>(part.actionCollection()->action(QStringLiteral("annotation_settings_width")));
    QVERIFY(freehand);
    QVERIFY(widthMenu);
    freehand->trigger();
    QVERIFY(freehand->isChecked());

    const QList<double> expectedWidths = {0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5, 4.0, 4.5, 5.0};
    QList<double> menuWidths;
    for (QAction *action : widthMenu->actions()) {
        if (action->isVisible()) {
            menuWidths.append(action->data().toDouble());
        }
    }
    QCOMPARE(menuWidths, expectedWidths);
    QVERIFY(widthMenu->currentAction());
    QCOMPARE(widthMenu->currentAction()->data().toDouble(), 0.3);
    QCOMPARE(widthMenu->toolTip(), widthMenu->currentAction()->text());
    QCOMPARE(widthMenu->icon().cacheKey(), widthMenu->currentAction()->icon().cacheKey());

    QWidget *viewport = part.m_pageView->viewport();
    const QList<double> widthsToDraw = {0.3, 0.1, 0.9, 1.0, 1.5};
    QList<QPoint> samplePoints;
    double previousCoverage = 0.0;
    double pixelsPerPoint = 0.0;
    for (qsizetype i = 0; i < widthsToDraw.size(); ++i) {
        const double width = widthsToDraw.at(i);
        auto *selectedWidth = widthMenu->action(expectedWidths.indexOf(width));
        QVERIFY(selectedWidth);
        if (i != 0) {
            selectedWidth->trigger();
        }
        QCOMPARE(widthMenu->currentAction(), selectedWidth);
        QCOMPARE(widthMenu->toolTip(), selectedWidth->text());
        QCOMPARE(widthMenu->icon().cacheKey(), selectedWidth->icon().cacheKey());

        const int y = viewport->height() * (0.28 + 0.11 * i);
        const QPoint start(viewport->width() * 0.32, y);
        const QPoint end(viewport->width() * 0.68, y);
        const QPoint sample((start.x() + end.x()) / 2, y);
        samplePoints.append(sample);
        QCOMPARE(inkCoverage(viewport->grab().toImage(), sample), 0.0);

        sendMouse(viewport, QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
        sendMouse(viewport, QEvent::MouseMove, end, Qt::NoButton, Qt::LeftButton);
        const QImage preview = viewport->grab().toImage();
        const double previewCoverage = inkCoverage(preview, sample);
        QVERIFY(preview.save(outputDir + QStringLiteral("/preview-%1.png").arg(width)));
        QVERIFY(previewCoverage > 0.03);
        if (i == 0) {
            pixelsPerPoint = previewCoverage / width;
        }
        QVERIFY(qAbs(previewCoverage - width * pixelsPerPoint) < 0.10);
        if (i > 1) {
            QVERIFY(previewCoverage > previousCoverage);
        }
        previousCoverage = previewCoverage;
        sendMouse(viewport, QEvent::MouseButtonRelease, end, Qt::LeftButton, Qt::NoButton);

        const auto annotations = part.m_document->page(0)->annotations();
        QCOMPARE(annotations.size(), i + 1);
        QCOMPARE(annotations.constLast()->subType(), Annotation::AInk);
        QCOMPARE(annotations.constLast()->style().width(), width);
        QTRY_VERIFY(inkCoverage(viewport->grab().toImage(), sample) > 0.03);
        const double renderedCoverage = inkCoverage(viewport->grab().toImage(), sample);
        qInfo("Width %.2f pt: preview %.3f px, PDF renderer %.3f px", width, previewCoverage, renderedCoverage);
        // Qt and Poppler quantize coverage differently at pixel boundaries.
        QVERIFY(qAbs(previewCoverage - renderedCoverage) < 1.0);
    }
    QVERIFY(viewport->grab().save(outputDir + QStringLiteral("/rendered.png")));

    // Select a fractional width, then leave that setting in the isolated profile.
    widthMenu->action(expectedWidths.indexOf(0.4))->trigger();
    if (freehand->isChecked()) {
        freehand->trigger();
    }
    const QPoint annotationPoint = samplePoints.first();
    const QLocale previousLocale;
    QLocale::setDefault(QLocale(QLocale::Turkish, QLocale::Turkey));
    bool editedProperties = false;
    QTimer watchdog;
    connect(&watchdog, &QTimer::timeout, this, [] {
        if (auto *dialog = QApplication::activeModalWidget()) {
            dialog->close();
        }
        if (auto *menu = QApplication::activePopupWidget()) {
            menu->close();
        }
    });
    watchdog.start(1500);
    QTimer::singleShot(30, this, [&] {
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        QVERIFY(menu);
        QAction *properties = nullptr;
        for (QAction *action : menu->actions()) {
            if (action->text() == QStringLiteral("&Properties")) {
                properties = action;
                break;
            }
        }
        QVERIFY(properties);
        QTimer::singleShot(30, this, [&] {
            auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            const auto inputs = dialog->findChildren<QDoubleSpinBox *>();
            QCOMPARE(inputs.size(), 1);
            auto *widthInput = inputs.first();
            QCOMPARE(widthInput->minimum(), 0.1);
            QCOMPARE(widthInput->singleStep(), 0.1);
            QCOMPARE(widthInput->value(), 0.3);
            widthInput->setFocus();
            widthInput->selectAll();
            QTest::keyClicks(widthInput, "0,45");
            widthInput->interpretText();
            QCOMPARE(widthInput->value(), 0.45);
            auto *buttons = dialog->findChild<QDialogButtonBox *>();
            QVERIFY(buttons);
            buttons->button(QDialogButtonBox::Ok)->click();
            editedProperties = true;
        });
        QTest::mouseClick(menu, Qt::LeftButton, Qt::NoModifier, menu->actionGeometry(properties).center());
    });
    sendMouse(viewport, QEvent::MouseButtonPress, annotationPoint, Qt::RightButton, Qt::RightButton);
    sendMouse(viewport, QEvent::MouseButtonRelease, annotationPoint, Qt::RightButton, Qt::NoButton);
    watchdog.stop();
    QLocale::setDefault(previousLocale);
    QVERIFY(editedProperties);
    QCOMPARE(part.m_document->page(0)->annotations().first()->style().width(), 0.45);

    QVERIFY(part.saveAs(QUrl::fromLocalFile(savedPdf)));
    // A separate part parses the saved on-disk PDF via the Poppler generator.
    Part reopened(nullptr, {});
    showPdf(reopened, savedPdf);
    QList<double> recovered;
    for (const auto *annotation : reopened.m_document->page(0)->annotations()) {
        QCOMPARE(annotation->subType(), Annotation::AInk);
        recovered.append(annotation->style().width());
    }
    QCOMPARE(recovered, (QList<double>{0.45, 0.1, 0.9, 1.0, 1.5}));
    auto *reopenedViewport = reopened.m_pageView->viewport();
    for (const QPoint &sample : samplePoints) {
        QTRY_VERIFY(inkCoverage(reopenedViewport->grab().toImage(), sample) > 0.03);
    }
    QVERIFY(reopenedViewport->grab().save(outputDir + QStringLiteral("/reopened.png")));
    QFile pdf(savedPdf);
    QVERIFY(pdf.open(QIODevice::ReadOnly));
    const QByteArray pdfData = pdf.readAll();
    QVERIFY(pdfData.contains("/Subtype /Ink"));
    for (const auto *width : {"/Border [0 0 0.45 ", "/Border [0 0 0.1 ", "/Border [0 0 0.9 "}) {
        QVERIFY2(pdfData.contains(width), width);
    }
}

void PartTest::restart()
{
    Part part(nullptr, {});
    showPdf(part, qEnvironmentVariable("OKULAR_INK_TEST_OUTPUT") + QStringLiteral("/ink-widths.pdf"));
    part.actionCollection()->action(QStringLiteral("annotation_freehand_line"))->trigger();
    auto *widthMenu = qobject_cast<KSelectAction *>(part.actionCollection()->action(QStringLiteral("annotation_settings_width")));
    QVERIFY(widthMenu);
    QVERIFY(widthMenu->currentAction());
    QCOMPARE(widthMenu->currentAction()->data().toDouble(), 0.4);
    QCOMPARE(widthMenu->toolTip(), widthMenu->currentAction()->text());
}

void PartTest::middleButtonScroll_data()
{
    QTest::addColumn<bool>("continuous");
    QTest::addColumn<bool>("withFreehand");
    QTest::newRow("continuous") << true << false;
    QTest::newRow("single-page-with-freehand") << false << true;
}

void PartTest::middleButtonScroll()
{
    QFETCH(bool, continuous);
    QFETCH(bool, withFreehand);
    Part part(nullptr, {});
    showPdf(part, qEnvironmentVariable("OKULAR_SCROLL_TEST_PDF"));
    auto *pageView = part.m_pageView.data();
    auto *viewport = pageView->viewport();
    auto *verticalBar = pageView->verticalScrollBar();
    View &view = *pageView;
    view.setCapability(View::Continuous, continuous);
    part.m_document->setViewportPage(0);
    QTRY_COMPARE(part.m_document->currentPage(), 0u);
    QCOMPARE(view.capability(View::Continuous).toBool(), continuous);
    const QVariant zoom = view.capability(View::Zoom);
    QVERIFY(zoom.toDouble() > 0);
    const unsigned int lastPage = part.m_document->pages() - 1;
    QVERIFY(lastPage >= 3);
    const int originalMaximum = verticalBar->maximum();

    auto *freehand = part.actionCollection()->action(QStringLiteral("annotation_freehand_line"));
    QVERIFY(freehand);
    if (withFreehand) {
        freehand->trigger();
        QVERIFY(freehand->isChecked());
    }

    const QPoint start = viewport->rect().center();
    const int horizontalPosition = pageView->horizontalScrollBar()->value();
    sendMouse(viewport, QEvent::MouseButtonPress, start, Qt::MiddleButton, Qt::MiddleButton);
    QCOMPARE(pageView->cursor().shape(), Qt::SizeVerCursor);
    const int initialPosition = verticalBar->value();
    QTest::qWait(80);
    QCOMPARE(verticalBar->value(), initialPosition);
    QCOMPARE(verticalBar->maximum(), originalMaximum);

    sendMouse(viewport, QEvent::MouseMove, start + QPoint(0, 26), Qt::NoButton, Qt::MiddleButton);
    QTRY_VERIFY_WITH_TIMEOUT(verticalBar->value() > initialPosition, 1000);
    if (!continuous) {
        QVERIFY(verticalBar->maximum() > originalMaximum);
        QCOMPARE(view.capability(View::Continuous).toBool(), false);
    }
    const int slowStart = verticalBar->value();
    QTest::qWait(220);
    const int slowDistance = verticalBar->value() - slowStart;
    QVERIFY(slowDistance > 0);

    sendMouse(viewport, QEvent::MouseMove, start + QPoint(20, 140), Qt::NoButton, Qt::MiddleButton);
    const int fastStart = verticalBar->value();
    QTest::qWait(220);
    const int fastDistance = verticalBar->value() - fastStart;
    QVERIFY2(fastDistance > slowDistance * 3, qPrintable(QStringLiteral("Slow %1 px, fast %2 px").arg(slowDistance).arg(fastDistance)));

    sendMouse(viewport, QEvent::MouseMove, start, Qt::NoButton, Qt::MiddleButton);
    const int pausedPosition = verticalBar->value();
    QTest::qWait(80);
    QCOMPARE(verticalBar->value(), pausedPosition);
    QCOMPARE(pageView->horizontalScrollBar()->value(), horizontalPosition);
    QCOMPARE(view.capability(View::Zoom), zoom);

    const QPoint farDown = start + QPoint(0, viewport->height() * 0.44);
    const QPoint farUp = start - QPoint(0, viewport->height() * 0.44);
    sendMouse(viewport, QEvent::MouseMove, farDown, Qt::NoButton, Qt::MiddleButton);
    QTRY_COMPARE_WITH_TIMEOUT(part.m_document->currentPage(), lastPage, 6000);
    QTRY_COMPARE_WITH_TIMEOUT(verticalBar->value(), verticalBar->maximum(), 2500);
    sendMouse(viewport, QEvent::MouseMove, farUp, Qt::NoButton, Qt::MiddleButton);
    QTRY_COMPARE_WITH_TIMEOUT(part.m_document->currentPage(), 0u, 6000);
    QTRY_COMPARE_WITH_TIMEOUT(verticalBar->value(), verticalBar->minimum(), 2500);

    sendMouse(viewport, QEvent::MouseMove, farDown, Qt::NoButton, Qt::MiddleButton);
    QTRY_VERIFY_WITH_TIMEOUT(part.m_document->currentPage() > 0, 2500);
    const auto pageOnRelease = part.m_document->currentPage();
    sendMouse(viewport, QEvent::MouseButtonRelease, farDown, Qt::MiddleButton, Qt::NoButton);
    QVERIFY(pageView->cursor().shape() != Qt::SizeVerCursor);
    QCOMPARE(view.capability(View::Continuous).toBool(), continuous);
    QCOMPARE(verticalBar->maximum(), originalMaximum);
    const int stoppedPosition = verticalBar->value();
    QTest::qWait(120);
    QCOMPARE(part.m_document->currentPage(), pageOnRelease);
    QCOMPARE(verticalBar->value(), stoppedPosition);
    QVERIFY(!part.isModified());
    QCOMPARE(freehand->isChecked(), withFreehand);

    const int scrolledPosition = verticalBar->value();
    const auto scrolledPage = part.m_document->currentPage();
    QWheelEvent scrollWheel(start, viewport->mapToGlobal(start), {}, {0, -120}, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(viewport, &scrollWheel);
    QTRY_VERIFY(verticalBar->value() > scrolledPosition || part.m_document->currentPage() > scrolledPage);
    QCOMPARE(view.capability(View::Zoom), zoom);
    QWheelEvent zoomWheel(start, viewport->mapToGlobal(start), {}, {0, 120}, Qt::NoButton, Qt::ControlModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(viewport, &zoomWheel);
    QTRY_VERIFY(view.capability(View::Zoom).toDouble() > zoom.toDouble());
}
}

QTEST_MAIN(Okular::PartTest)
#include "ink-width-test.moc"
