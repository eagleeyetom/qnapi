#include <QTemporaryDir>
#include <QtTest>

#include "libqnapi.h"
#include "parser/backuplangargparser.h"
#include "parser/cliargparsersexecutor.h"
#include "parser/dontshowlistargparser.h"
#include "parser/downloadsubtitlesargparser.h"
#include "parser/extensionargparser.h"
#include "parser/formatargparser.h"
#include "parser/langargparser.h"
#include "parser/quietbatchargparser.h"
#include "parser/showhelpargparser.h"
#include "parser/showhelplanguagesargparser.h"
#include "parser/showversionargparser.h"
#include "parser/showlistargparser.h"
#include "qnapicommand.h"
#include "testutils.h"

// the same parsers, in the same order, as qnapic's main()
static QList<QSharedPointer<CliArgParser>> cliParsers() {
  return {QSharedPointer<CliArgParser>(new ShowHelpArgParser()),
          QSharedPointer<CliArgParser>(new ShowVersionArgParser()),
          QSharedPointer<CliArgParser>(new ShowHelpLanguagesArgParser()),
          QSharedPointer<CliArgParser>(new QuietBatchArgParser()),
          QSharedPointer<CliArgParser>(new ShowListArgParser()),
          QSharedPointer<CliArgParser>(new DontShowListArgParser()),
          QSharedPointer<CliArgParser>(new LangArgParser()),
          QSharedPointer<CliArgParser>(new BackupLangArgParser()),
          QSharedPointer<CliArgParser>(new FormatArgParser()),
          QSharedPointer<CliArgParser>(new ExtensionArgParser()),
          QSharedPointer<CliArgParser>(new DownloadSubtitlesArgParser())};
}

class TestCliArgs : public QObject {
  Q_OBJECT

  QTemporaryDir tmp;
  QNapiConfig config;

 private slots:
  void initTestCase() {
    QVERIFY(tmp.isValid());
    config = ConfigReader(tmp.path(), LibQNapi::staticConfig(),
                          LibQNapi::subtitleDownloadEngineRegistry())
                 .readPortableConfig(tmp.filePath("none.ini"));
  }

  void extension_data() {
    QTest::addColumn<QString>("extension");
    QTest::addColumn<bool>("valid");
    QTest::newRow("srt") << "srt" << true;
    QTest::newRow("letters and digits") << "SRT2" << true;
    QTest::newRow("dot") << "s.rt" << false;
    QTest::newRow("empty") << "" << false;
    QTest::newRow("non-ASCII") << QString::fromUtf8("ąę") << false;
    QTest::newRow("trailing space") << "txt " << false;
  }

  void extension() {
    QFETCH(QString, extension);
    QFETCH(bool, valid);
    const auto result = ExtensionArgParser().parse({"-e", extension}, config);
    QCOMPARE(std::holds_alternative<CliArgParser::ParseError>(result), !valid);
    QCOMPARE(std::holds_alternative<CliArgParser::ParsedModifier>(result),
             valid);
    if (valid) {
      QCOMPARE(std::get<CliArgParser::ParsedModifier>(result)
                   .refinedConfig.postProcessingConfig()
                   .subExtension(),
               extension);
    }
  }

  void language() {
    const auto ok = LangArgParser().parse({"--lang", "pl"}, config);
    QVERIFY(std::holds_alternative<CliArgParser::ParsedModifier>(ok));
    QCOMPARE(std::get<CliArgParser::ParsedModifier>(ok)
                 .refinedConfig.generalConfig()
                 .language(),
             QString("pl"));
    QVERIFY(std::holds_alternative<CliArgParser::ParseError>(
        LangArgParser().parse({"-l", "xx"}, config)));
    QVERIFY(std::holds_alternative<CliArgParser::ParseError>(
        LangArgParser().parse({"-l"}, config)));
    QVERIFY(std::holds_alternative<CliArgParser::NothingParsed>(
        LangArgParser().parse({"movie.avi"}, config)));
  }

  void downloadCommand() {
    QString movie = tmp.filePath("movie.avi");
    QVERIFY(TestUtils::writeFile(movie, "x"));
    auto result = CliArgParsersExecutor::executeParsers(
        cliParsers(),
        {"-q", "-l", "pl", "-lb", "en", "-f", "srt", "-e", "txt", movie,
         "missing.avi"},
        config);
    auto command = std::get_if<CliArgParser::ParsedCommand>(&result);
    QVERIFY(command);
    QVERIFY(std::holds_alternative<QNapiCommand::DownloadSubtitles>(
        command->command));
    QVERIFY(!std::holds_alternative<QNapiCommand::ShowHelp>(command->command));
    QCOMPARE(std::get<QNapiCommand::DownloadSubtitles>(command->command)
                 .movieFilePaths,
             QStringList({movie}));

    const QNapiConfig refined = command->refinedConfig;
    QVERIFY(refined.generalConfig().quietBatch());
    QCOMPARE(refined.generalConfig().language(), QString("pl"));
    QCOMPARE(refined.generalConfig().backupLanguage(), QString("en"));
    QCOMPARE(refined.postProcessingConfig().subFormat(), QString("srt"));
    QCOMPARE(refined.postProcessingConfig().subExtension(), QString("txt"));
  }

  void helpCommandWins() {
    auto result =
        CliArgParsersExecutor::executeParsers(cliParsers(), {"-h"}, config);
    auto command = std::get_if<CliArgParser::ParsedCommand>(&result);
    QVERIFY(command);
    QVERIFY(std::holds_alternative<QNapiCommand::ShowHelp>(command->command));
  }

  void versionCommand() {
    for (const QString &flag : QStringList{"-v", "--version"}) {
      auto result =
          CliArgParsersExecutor::executeParsers(cliParsers(), {flag}, config);
      auto command = std::get_if<CliArgParser::ParsedCommand>(&result);
      QVERIFY2(command, qPrintable(flag));
      QVERIFY2(
          std::holds_alternative<QNapiCommand::ShowVersion>(command->command),
          qPrintable(flag));
    }
    QVERIFY(std::holds_alternative<CliArgParser::NothingParsed>(
        ShowVersionArgParser().parse({"movie.avi"}, config)));
    std::optional<CliArgParser::HelpInfo> help =
        ShowVersionArgParser().helpInfo();
    QVERIFY(help);
    QCOMPARE(help.value().shortSwitch, QString("-v"));
    QCOMPARE(help.value().longSwitch, QString("--version"));
  }

  void noCommand() {
    auto result =
        CliArgParsersExecutor::executeParsers(cliParsers(), {"-q"}, config);
    QVERIFY(std::holds_alternative<CliArgParser::NothingParsed>(result));
  }

  void parseError() {
    auto result = CliArgParsersExecutor::executeParsers(cliParsers(),
                                                        {"-e", "a.b"}, config);
    auto error = std::get_if<CliArgParser::ParseError>(&result);
    QVERIFY(error);
    QVERIFY(error->errorMessage.contains("a.b"));
  }
};

QTEST_GUILESS_MAIN(TestCliArgs)
#include "tst_cliargs.moc"
