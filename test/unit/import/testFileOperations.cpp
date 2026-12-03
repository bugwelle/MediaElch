#include "test/test_helpers.h"

#include "import/FileWorker.h"
#include "import/MyFile.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>

namespace {

void writeFile(const QString& path, const QByteArray& contents)
{
    QFile file(path);
    REQUIRE(file.open(QIODevice::WriteOnly));
    REQUIRE(file.write(contents) == contents.size());
}

QByteArray readFile(const QString& path)
{
    QFile file(path);
    REQUIRE(file.open(QIODevice::ReadOnly));
    return file.readAll();
}

} // namespace

TEST_CASE("Import copies preserve binary contents and sources", "[import][file_operations]")
{
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    const auto source = directory.filePath("source.bin");
    const auto destination = directory.filePath("destination.bin");
    const int size = GENERATE(0, 1, 4096, 4097, 12345);
    QByteArray contents(size, '\0');
    for (int i = 0; i < size; ++i) {
        contents[i] = static_cast<char>(i % 256);
    }
    writeFile(source, contents);
    MyFile file(source);

    REQUIRE(file.copy(destination));

    CHECK(readFile(source) == contents);
    CHECK(readFile(destination) == contents);
    CHECK_FALSE(file.isOpen());
}

TEST_CASE("Import copy failures preserve existing files", "[import][file_operations]")
{
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    const auto source = directory.filePath("source.bin");
    QString destination = directory.filePath("destination.bin");
    writeFile(source, "source contents");
    MyFile file(source);

    SECTION("existing destination")
    {
        writeFile(destination, "existing destination");

        CHECK_FALSE(file.copy(destination));

        CHECK(readFile(destination) == "existing destination");
    }

    SECTION("same file")
    { CHECK_FALSE(file.copy(source)); }

    SECTION("missing destination directory")
    {
        destination = directory.filePath("missing/destination.bin");

        CHECK_FALSE(file.copy(destination));

        CHECK_FALSE(QFile::exists(destination));
    }

    SECTION("directory destination")
    {
        REQUIRE(QDir(directory.path()).mkdir("destination.bin"));

        CHECK_FALSE(file.copy(destination));

        CHECK(QFileInfo(destination).isDir());
    }

    CHECK(readFile(source) == "source contents");
}

TEST_CASE("Import copy rejects missing and invalid sources without leaving output", "[import][file_operations]")
{
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    QString source;
    const auto destination = directory.filePath("destination.bin");

    SECTION("missing source")
    { source = directory.filePath("missing.bin"); }

    SECTION("empty source path")
    { source.clear(); }

    SECTION("directory source")
    { source = directory.path(); }

    MyFile file(source);

    CHECK_FALSE(file.copy(destination));

    CHECK_FALSE(QFile::exists(destination));
}

TEST_CASE("Import workers finish mixed batches without overwriting destinations", "[import][file_operations]")
{
    const bool move = GENERATE(false, true);
    CAPTURE(move);
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    const auto first = directory.filePath("a-source.bin");
    const auto firstDestination = directory.filePath("a-destination.bin");
    const auto missing = directory.filePath("b-missing.bin");
    const auto missingDestination = directory.filePath("b-destination.bin");
    const auto blocked = directory.filePath("c-source.bin");
    const auto blockedDestination = directory.filePath("c-destination.bin");
    const auto last = directory.filePath("d-source.bin");
    const auto lastDestination = directory.filePath("d-destination.bin");
    writeFile(first, "first");
    writeFile(blocked, "blocked source");
    writeFile(blockedDestination, "existing destination");
    writeFile(last, "last");

    FileWorker worker;
    worker.setFiles({{first, firstDestination},
        {missing, missingDestination},
        {blocked, blockedDestination},
        {last, lastDestination}});
    QSignalSpy finished(&worker, &FileWorker::sigFinished);

    if (move) {
        worker.moveFiles();
    } else {
        worker.copyFiles();
    }

    CHECK(finished.size() == 1);
    CHECK(readFile(firstDestination) == "first");
    CHECK(readFile(lastDestination) == "last");
    CHECK(QFile::exists(first) == !move);
    CHECK(QFile::exists(last) == !move);
    CHECK_FALSE(QFile::exists(missingDestination));
    CHECK(readFile(blocked) == "blocked source");
    CHECK(readFile(blockedDestination) == "existing destination");
}

TEST_CASE("Empty import batches finish exactly once", "[import][file_operations]")
{
    FileWorker worker;
    QSignalSpy finished(&worker, &FileWorker::sigFinished);

    SECTION("copy")
    { worker.copyFiles(); }

    SECTION("move")
    { worker.moveFiles(); }

    CHECK(finished.size() == 1);
}
