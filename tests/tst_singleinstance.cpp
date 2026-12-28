#include <QtTest>
#include <memory>

#include "utils/singleinstance.h"

class TestSingleInstance : public QObject {
  Q_OBJECT

  // unique, so that a parallel run of the tests does not interfere
  const QString appName =
      QString("qnapi-test-%1").arg(QCoreApplication::applicationPid());

  // Sends as another process does: the primary instance's event loop runs.
  bool send(const SingleInstance& from, const QString& message) {
    bool sent = false;
    std::unique_ptr<QThread> thread(
        QThread::create([&] { sent = from.sendToPrimary(message); }));
    thread->start();
    if (!QTest::qWaitFor([&] { return thread->isFinished(); }, 10000))
      thread->wait();
    return sent;
  }

 private slots:
  void onlyTheFirstIsPrimary() {
    auto first = std::make_unique<SingleInstance>(appName);
    QVERIFY(first->isPrimary());
    QVERIFY(!SingleInstance(appName).isPrimary());
    QVERIFY(SingleInstance(appName + "-other").isPrimary());

    first.reset();
    QVERIFY(SingleInstance(appName).isPrimary());
  }

  void messagesArriveUnchanged_data() {
    QTest::addColumn<QString>("message");
    QTest::newRow("path") << "/films/movie.avi";
    QTest::newRow("spaces") << "C:/My  Films/a movie .avi";
    QTest::newRow("Polish letters")
        << QString::fromUtf8("/filmy/Zażółć gęślą jaźń.mkv");
    QTest::newRow("quotes and line break") << "/films/\"a\" 'b'\nc.avi";
    // the previous implementation cut messages to 2 KB on Windows
    QTest::newRow("long") << QString(100000, 'x');
  }

  void messagesArriveUnchanged() {
    QFETCH(QString, message);
    SingleInstance primary(appName);
    SingleInstance secondary(appName);
    QSignalSpy spy(&primary, &SingleInstance::messageReceived);
    QVERIFY(send(secondary, message));
    QTRY_COMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toString(), message);
  }

  // e.g. several files opened at once in the file manager
  void manySendersAtOnce() {
    SingleInstance primary(appName);
    SingleInstance secondary(appName);
    QSignalSpy spy(&primary, &SingleInstance::messageReceived);

    const int count = 30;
    QAtomicInt sent;
    std::vector<std::unique_ptr<QThread>> threads;
    for (int i = 0; i < count; ++i) {
      threads.emplace_back(QThread::create([&, i] {
        if (secondary.sendToPrimary(QString::number(i))) ++sent;
      }));
      threads.back()->start();
    }
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), count, 10000);
    for (auto& thread : threads) QVERIFY(thread->wait(10000));
    QCOMPARE(sent.loadRelaxed(), count);

    QSet<QString> received;
    for (const auto& arguments : spy) received << arguments.at(0).toString();
    QCOMPARE(received.size(), count);
  }

  void sendingFailsWithoutPrimary() {
    auto primary = std::make_unique<SingleInstance>(appName);
    SingleInstance secondary(appName);
    primary.reset();
    QVERIFY(!secondary.sendToPrimary("x", 200));
  }
};

QTEST_GUILESS_MAIN(TestSingleInstance)
#include "tst_singleinstance.moc"
