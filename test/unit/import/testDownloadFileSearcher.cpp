#include "test/test_helpers.h"

#include "import/DownloadFileSearcher.h"

#include <QFile>
#include <QTemporaryDir>

namespace {

using Searcher = mediaelch::DownloadFileSearcher;

void writeFile(const QString& path, const QByteArray& contents)
{
    REQUIRE(QDir().mkpath(QFileInfo(path).absolutePath()));
    QFile file(path);
    REQUIRE(file.open(QIODevice::WriteOnly));
    REQUIRE(file.write(contents) == contents.size());
}

void checkImports(Searcher& searcher, const mediaelch::DirectoryPath& root)
{
    const QMap<QString, Searcher::Import> imports = searcher.imports();
    REQUIRE(imports.keys() == QStringList{"Gig", "Movie", "Show"});
    CHECK(imports.value("Movie").files == QStringList{root.filePath("Movie.clip")});
    CHECK(imports.value("Movie").extraFiles == QStringList{root.filePath("Movie.subs")});
    CHECK(imports.value("Movie").size == 9.0);
    CHECK(imports.value("Show").files == QStringList{root.filePath("nested/Show.episode")});
    CHECK(imports.value("Gig").files == QStringList{root.filePath("Gig.gig")});
}

void checkPackages(Searcher& searcher, const mediaelch::DirectoryPath& root)
{
    const QMap<QString, Searcher::Package> packages = searcher.packages();
    REQUIRE(packages.keys() == QStringList{"Bundle"});
    QStringList files = packages.value("Bundle").files;
    files.sort();
    CHECK(files == QStringList{root.filePath("Bundle.part1.rar"), root.filePath("Bundle.part2.rar")});
    CHECK(packages.value("Bundle").size == 7.0);
}

} // namespace

TEST_CASE("Download scanning uses injected directories and filters", "[import][file_search]")
{
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    const mediaelch::DirectoryPath selected(directory.filePath("selected"));
    const mediaelch::DirectoryPath other(directory.filePath("other"));
    writeFile(selected.filePath("Movie.clip"), "video");
    writeFile(selected.filePath("Movie.subs"), "text");
    writeFile(selected.filePath("Orphan.subs"), "no matching media");
    writeFile(selected.filePath("nested/Show.episode"), "episode");
    writeFile(selected.filePath("Gig.gig"), "concert");
    writeFile(selected.filePath("ignored.mkv"), "not selected by the custom filters");
    writeFile(selected.filePath("Bundle.part1.rar"), "one");
    writeFile(selected.filePath("Bundle.part2.rar"), "two!");
    writeFile(other.filePath("Other.other"), "other");
    Searcher::Config config;
    config.directories = {selected};
    config.importFilters = {"*.clip", "*.episode", "*.gig", "*.clip"};
    config.subtitleFilters = {"*.subs"};

    SECTION("imports include matching subtitles and exclude orphan subtitles")
    {
        bool finished = false;
        Searcher searcher(config, false, true);
        QObject::connect(&searcher, &Searcher::sigScanFinished, &searcher, [&finished]() { finished = true; });

        searcher.scan();

        CHECK(finished);
        checkImports(searcher, selected);
        CHECK(searcher.packages().isEmpty());
    }

    SECTION("archive-only scanning groups multipart archives")
    {
        Searcher searcher(config, true, false);

        searcher.scan();

        checkPackages(searcher, selected);
        CHECK(searcher.imports().isEmpty());
    }

    SECTION("both modes can be scanned together")
    {
        Searcher searcher(config, true, true);

        searcher.scan();

        checkImports(searcher, selected);
        checkPackages(searcher, selected);
    }

    SECTION("both modes can be disabled")
    {
        Searcher searcher(config, false, false);

        searcher.scan();

        CHECK(searcher.imports().isEmpty());
        CHECK(searcher.packages().isEmpty());
    }

    SECTION("instances retain independent snapshots of caller configuration")
    {
        Searcher first(config, false, true);
        config.directories = {other};
        config.importFilters = {"*.other"};
        config.subtitleFilters.clear();
        Searcher second(config, false, true);

        first.scan();
        second.scan();

        checkImports(first, selected);
        const QMap<QString, Searcher::Import> imports = second.imports();
        REQUIRE(imports.keys() == QStringList{"Other"});
        CHECK(imports.value("Other").files == QStringList{other.filePath("Other.other")});
        CHECK(imports.value("Other").extraFiles.isEmpty());
    }
}
