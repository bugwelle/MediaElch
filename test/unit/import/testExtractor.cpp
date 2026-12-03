#include "test/test_helpers.h"

#include "import/Extractor.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEvent>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

namespace {

// Keep settings changes in memory; never alter the user's configured extractor.
class ImportTestSettings : public Settings
{
public:
    ImportTestSettings() : Settings(nullptr) { beginTransaction(); }
};

void waitForFinished(QSignalSpy& finished)
{
    if (finished.isEmpty()) {
        REQUIRE(finished.wait(5000));
    }
    REQUIRE(finished.size() == 1);
}

} // namespace

TEST_CASE("Extraction validates input and reports process failures", "[import][extractor]")
{
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    ImportTestSettings settings;
    ImportSettings imports(settings);
    imports.init();
    imports.setUnrar(QString::fromUtf8(MEDIAELCH_TEST_EXTRACTION_TOOL));
    Extractor extractor(imports);
    QSignalSpy finished(&extractor, &Extractor::sigFinished);
    QSignalSpy errors(&extractor, &Extractor::sigError);
    QStringList archives{directory.filePath("success.rar")};
    bool expectError = true;

    SECTION("no RAR volumes")
    { archives = QStringList{directory.filePath("movie.mkv")}; }

    SECTION("missing executable")
    { imports.setUnrar(directory.filePath("missing-tool")); }

    SECTION("existing file that cannot be executed")
    {
        const auto tool = directory.filePath("invalid-tool");
        QFile file(tool);
        REQUIRE(file.open(QIODevice::WriteOnly));
        REQUIRE(file.write("not an executable") > 0);
        file.close();
        imports.setUnrar(tool);
    }

    SECTION("nonzero exit status")
    {
        archives = QStringList{directory.filePath("failure.rar")};
        expectError = false; // The exit status is reported through sigFinished.
    }

    SECTION("stderr failure")
    { archives = QStringList{directory.filePath("stderr.rar")}; }

    extractor.extract("package", archives, {});
    waitForFinished(finished);

    CHECK(finished.first().at(0).toString() == "package");
    CHECK_FALSE(finished.first().at(1).toBool());
    CHECK(errors.size() == (expectError ? 1 : 0));

    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    CHECK(extractor.findChildren<QProcess*>().isEmpty());
}

TEST_CASE("Successful extraction reports progress and retains the archive", "[import][extractor]")
{
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    const auto archive = directory.filePath("success.rar");
    QFile file(archive);
    REQUIRE(file.open(QIODevice::WriteOnly));
    REQUIRE(file.write("archive contents") > 0);
    file.close();

    ImportTestSettings settings;
    ImportSettings imports(settings);
    imports.init();
    imports.setUnrar(QString::fromUtf8(MEDIAELCH_TEST_EXTRACTION_TOOL));
    Extractor extractor(imports);
    QSignalSpy finished(&extractor, &Extractor::sigFinished);
    QSignalSpy progress(&extractor, &Extractor::sigProgress);
    QSignalSpy errors(&extractor, &Extractor::sigError);

    extractor.extract("package", {archive}, "password with spaces");
    waitForFinished(finished);

    CHECK(finished.first().at(1).toBool());
    REQUIRE(progress.size() == 1);
    CHECK(progress.first().at(0).toString() == "package");
    CHECK(progress.first().at(1).toInt() == 42);
    CHECK(errors.isEmpty());
    REQUIRE(file.open(QIODevice::ReadOnly));
    CHECK(file.readAll() == "archive contents");
}

TEST_CASE("Extraction cancellation affects only the selected package", "[import][extractor]")
{
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    ImportTestSettings settings;
    ImportSettings imports(settings);
    imports.init();
    imports.setUnrar(QString::fromUtf8(MEDIAELCH_TEST_EXTRACTION_TOOL));
    Extractor extractor(imports);
    QSignalSpy finished(&extractor, &Extractor::sigFinished);
    QSignalSpy progress(&extractor, &Extractor::sigProgress);

    extractor.extract("cancelled", {directory.filePath("cancel.rar")}, {});
    if (progress.isEmpty()) {
        REQUIRE(progress.wait(5000));
    }
    extractor.extract("successful", {directory.filePath("success.rar")}, {});
    extractor.stopExtraction("cancelled");

    QElapsedTimer timer;
    timer.start();
    while (finished.size() < 2 && timer.elapsed() < 5000) {
        finished.wait(100);
    }

    REQUIRE(finished.size() == 2);
    QMap<QString, bool> outcomes;
    for (const auto& event : finished) {
        outcomes.insert(event[0].toString(), event[1].toBool());
    }
    CHECK_FALSE(outcomes.value("cancelled", true));
    CHECK(outcomes.value("successful", false));

    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    CHECK(extractor.findChildren<QProcess*>().isEmpty());
}
