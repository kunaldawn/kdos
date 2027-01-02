/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   checklistviewtest — the model knows when its list is on screen
 *
 * The model asks fwupd only while the list is shown, so a view that said so
 * too early would start fwupd in the middle of the login. The two cases that
 * look visible and are not: a popup that is closed, whose items stay visible
 * in a hidden window, and a page of the welcome tour that is not the current
 * one, which its column view disables.
 */

#include <KLocalizedQmlContext>

#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

class ChecklistViewTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        qputenv("PATH", QByteArray(QByteArray(KDOS_FAKE_KDOS_DIR) + ":/usr/bin:/bin"));
        qputenv("KDOS_FAKE_STATE", QFile::encodeName(m_dir.filePath(QStringLiteral("state"))));
        qputenv("KDOS_FAKE_LOG", QFile::encodeName(m_dir.filePath(QStringLiteral("log"))));
        QFile state(m_dir.filePath(QStringLiteral("state")));
        QVERIFY(state.open(QIODevice::WriteOnly));
        state.write("unknown firmware\n");
    }

    void shownFollowsTheScreen()
    {
        QQmlEngine engine;
        KLocalization::setupLocalizedContext(&engine);
        engine.addImportPath(QStringLiteral(KDOS_MODULE_DIR));
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nimport org.kdos.checklist\n"
                          "Item { id: page; property alias list: view\n"
                          "ChecklistView { id: view; width: 400 } }",
                          QUrl());
        std::unique_ptr<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        auto *page = qobject_cast<QQuickItem *>(object.get());
        QVERIFY(page);
        auto *view = page->property("list").value<QQuickItem *>();
        QVERIFY(view);
        auto *model = view->property("checklist").value<QObject *>();
        QVERIFY(model);
        const auto shown = [model] {
            return model->property("shown").toBool();
        };
        QVERIFY(model->property("shown").isValid());
        QVERIFY(!shown());

        /* A closed popup: in a window nobody has shown. */
        QQuickWindow window;
        window.resize(400, 400);
        page->setParentItem(window.contentItem());
        QVERIFY(page->isVisible());
        QVERIFY(!shown());

        window.show();
        QTRY_VERIFY(shown());
        QTRY_VERIFY_WITH_TIMEOUT(model->property("checking").toBool(), 5000);

        /* Another page of the tour is the current one. */
        page->setEnabled(false);
        QTRY_VERIFY(!shown());
        page->setEnabled(true);
        QTRY_VERIFY(shown());

        page->setVisible(false);
        QTRY_VERIFY(!shown());
        page->setVisible(true);
        QTRY_VERIFY(shown());

        window.hide();
        QTRY_VERIFY(!shown());
        QVERIFY(!model->property("checking").toBool());
        page->setParentItem(nullptr);
    }
};

QTEST_MAIN(ChecklistViewTest)

#include "checklistviewtest.moc"
