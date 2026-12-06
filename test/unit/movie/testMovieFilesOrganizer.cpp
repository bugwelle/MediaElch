#include "test/test_helpers.h"

#include "file_search/MovieFilesOrganizer.h"
#include "file_search/movie/MovieDirScan.h"

#include <QFile>
#include <QTemporaryDir>

TEST_CASE("Movie organization uses injected configuration", "[file_search][movie]")
{
    SECTION("organizing uses its own filters and excluded words")
    {
        QTemporaryDir directory;
        REQUIRE(directory.isValid());
        const QString movieName = "Feature.KEEP.LOCALDROP.scanmovie";
        const QString movie = directory.filePath(movieName);
        const QString ignored = directory.filePath("ignored.mkv");
        for (const QString& path : {movie, ignored}) {
            QFile file(path);
            REQUIRE(file.open(QIODevice::WriteOnly));
        }
        mediaelch::FileFilter filter({"*.scanmovie"});
        const QString sharedBefore = NameFormatter::formatName("Feature.KEEP.LOCALDROP");
        MovieFilesOrganizer organizer({filter, {"LOCALDROP"}});

        organizer.moveToDirs(mediaelch::DirectoryPath(directory.path()));

        CHECK(QFile::exists(directory.filePath("Feature KEEP/" + movieName)));
        CHECK_FALSE(QFile::exists(movie));
        CHECK(QFile::exists(ignored));
        CHECK(NameFormatter::formatName("Feature.KEEP.LOCALDROP") == sharedBefore);
    }

    SECTION("legacy scanning uses folder and file exclusions")
    {
        QTemporaryDir directory;
        REQUIRE(directory.isValid());
        REQUIRE(QDir(directory.path()).mkpath("blocked"));
        for (const QString& name : {"Keep.scanmovie", "skip.scanmovie", "default.mkv", "blocked/Hidden.scanmovie"}) {
            QFile file(directory.filePath(name));
            REQUIRE(file.open(QIODevice::WriteOnly));
        }
        mediaelch::FileFilter filter({"*.scanmovie"});
        filter.folderExcludes = {QRegularExpression("^blocked$")};
        filter.fileExcludes = {QRegularExpression("^skip")};
        mediaelch::MovieDirScan scanner(filter);
        QVector<QStringList> contents;

        scanner.scanDir(directory.path(), directory.path(), contents, false, true);

        REQUIRE(contents.size() == 1);
        CHECK(contents.first() == QStringList{QDir::toNativeSeparators(directory.filePath("Keep.scanmovie"))});
    }
}
