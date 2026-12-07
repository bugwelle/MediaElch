#include "test/test_helpers.h"

#include "data/Subtitle.h"
#include "globals/Manager.h"
#include "renamer/MovieRenamer.h"
#include "settings/RenamingConfiguration.h"
#include "ui/renamer/MovieRenamerDialog.h"

#include <QCoreApplication>
#include <QFile>
#include <QNetworkProxy>
#include <QProcess>
#include <QSettings>
#include <QSqlQuery>
#include <QTemporaryDir>

namespace {

constexpr auto worker = "Movie subtitles in an isolated profile";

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

void configureProfile()
{
    const auto profile = qEnvironmentVariable("MEDIAELCH_UI_PROFILE");
    REQUIRE_FALSE(profile.isEmpty());

    QCoreApplication::setOrganizationName("MediaElch");
    QCoreApplication::setApplicationName("MediaElch Renamer Test");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, profile + "/config");
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, profile + "/system-config");
    REQUIRE_FALSE(QFile::exists(Settings::applicationDir() + "/advancedsettings.xml"));

    auto* settings = &Manager::instance(QCoreApplication::instance())->settings();
    REQUIRE(settings->settings()->fileName().startsWith(profile + '/'));
    REQUIRE(settings->databaseDir().toString().startsWith(profile + '/'));
    settings->loadSettings();
    Manager::instance()->initialize();
    settings->setAutoLoadStreamDetails(false);
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 1));
}

struct MovieFixture
{
    QTemporaryDir library;
    Movie movie;
    mediaelch::RenamingConfiguration renaming{*Settings::instance()};
    MovieRenamerDialog dialog{renaming};
    RenamerConfig config;

    MovieFixture()
    {
        REQUIRE(library.isValid());
        writeFile(path("part1.mkv"), "first video");
        writeFile(path("part10.mkv"), "second video");

        movie.setTitle("Film");
        movie.setFiles({mediaelch::FilePath(path("part1.mkv")), mediaelch::FilePath(path("part10.mkv"))});
        movie.setInSeparateFolder(true);
        mediaelch::MoviePersistence persistence{*Manager::instance()->database()};
        persistence.addMovie(&movie, mediaelch::DirectoryPath(library.path()));
        REQUIRE(movie.databaseId().isValid());

        config = dialog.configuration();
        config.renameFiles = true;
        config.filePattern = "<title>.<extension>";
        config.filePatternMulti = "<title> CD<partNo>.<extension>";
    }

    QString path(const QString& name) const { return library.filePath(name); }

    Subtitle* track(const QStringList& files, const QString& language, bool forced = false)
    {
        auto* subtitle = new Subtitle(&movie);
        subtitle->setLanguage(language);
        subtitle->setForced(forced);
        subtitle->setFiles(files);
        movie.addSubtitle(subtitle, true);

        for (const auto& file : files) {
            writeFile(path(file), file.toUtf8());
        }
        return subtitle;
    }

    Renamer::RenameError rename()
    {
        MovieRenamer renamer(config, &dialog);
        return renamer.renameMovie(movie);
    }

    void checkVideoPaths(const QStringList& names)
    {
        QStringList expected;
        for (const auto& name : names) {
            expected << path(name);
            CHECK(QFile::exists(path(name)));
        }
        CHECK(movie.files().toStringList() == expected);

        QSqlQuery query(Manager::instance()->database()->db());
        query.prepare("SELECT file FROM movieFiles WHERE idMovie=:id ORDER BY idFile");
        query.bindValue(":id", movie.databaseId().toInt());
        REQUIRE(query.exec());

        QStringList stored;
        while (query.next()) {
            stored << QString::fromUtf8(query.value(0).toByteArray());
        }
        CHECK(stored == expected);
    }

    void checkSubtitle(Subtitle* subtitle, const QStringList& expected, const QStringList& originals)
    {
        REQUIRE(expected.size() == originals.size());
        CHECK(subtitle->files() == expected);
        for (int i = 0; i < expected.size(); ++i) {
            CHECK(readFile(path(expected[i])) == originals[i].toUtf8());
            if (expected[i] != originals[i]) {
                CHECK_FALSE(QFile::exists(path(originals[i])));
            }
        }
    }
};

} // namespace

TEST_CASE("Movie subtitles remain associated with their video part", "[ui][renamer][movie][subtitle]")
{
    const auto section = GENERATE("tracked subtitles",
        "dotted video prefixes",
        "paired subtitle files",
        "untracked subtitles",
        "subtitle destination collision",
        "partial video failure",
        "preview leaves subtitles unchanged",
        "paired subtitle partial failure",
        "single-file custom subtitle names",
        "partly matching subtitle pair",
        "invalid templates leave files untouched",
        "unused invalid templates do not block renaming",
        "injected filters and naming rules",
        "empty subtitle filters");
    CAPTURE(section);

    QTemporaryDir profile;
    REQUIRE(profile.isValid());

    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("MEDIAELCH_UI_PROFILE", profile.path());
    env.insert("XDG_CONFIG_HOME", profile.filePath("config"));
    env.insert("XDG_CONFIG_DIRS", profile.filePath("system-config"));
    env.insert("XDG_DATA_HOME", profile.filePath("data"));
    env.insert("XDG_CACHE_HOME", profile.filePath("cache"));

    QProcess process;
    process.setProcessEnvironment(env);
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.start(QCoreApplication::applicationFilePath(), {worker, "--section", section, "--warn", "NoTests"});
    REQUIRE(process.waitForStarted(5000));

    const bool finished = process.waitForFinished(30000);
    if (!finished) {
        process.kill();
        process.waitForFinished();
    }

    INFO(process.readAll().toStdString());
    REQUIRE(finished);
    REQUIRE(process.exitStatus() == QProcess::NormalExit);
    REQUIRE(process.exitCode() == 0);
}
TEST_CASE("Movie subtitles in an isolated profile", "[.movie-subtitle-worker]")
{
    configureProfile();
    MovieFixture fixture;

    SECTION("empty subtitle filters")
    {
        fixture.movie.setFiles({mediaelch::FilePath(fixture.path("part1.mkv"))});
        writeFile(fixture.path("part1.en.srt"), "unselected subtitles");
        fixture.config.subtitleFilters.fileGlob.clear();

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        fixture.checkVideoPaths({"Film.mkv"});
        CHECK(readFile(fixture.path("part1.en.srt")) == "unselected subtitles");
        CHECK_FALSE(QFile::exists(fixture.path("Film.en.srt")));
    }

    SECTION("injected filters and naming rules")
    {
        fixture.movie.setFiles({mediaelch::FilePath(fixture.path("part1.mkv"))});
        writeFile(fixture.path("part1.nfo"), "movie metadata");
        writeFile(fixture.path("part1.en.localcaption"), "custom subtitles");
        writeFile(fixture.path("part1.fr.srt"), "unselected subtitles");
        fixture.config.subtitleFilters = mediaelch::FileFilter({"*.localcaption"});
        fixture.config.dataFiles[DataFileType::MovieNfo] = {
            DataFile(DataFileType::MovieNfo, "<baseFileName>.metadata.nfo", 0)};
        MovieRenamer renamer(fixture.config, &fixture.dialog);
        fixture.config.subtitleFilters.fileGlob = {"*.ignored"};
        fixture.config.dataFiles.clear();

        REQUIRE(renamer.renameMovie(fixture.movie) == Renamer::RenameError::None);

        fixture.checkVideoPaths({"Film.mkv"});
        CHECK(readFile(fixture.path("Film.metadata.nfo")) == "movie metadata");
        CHECK(readFile(fixture.path("Film.en.localcaption")) == "custom subtitles");
        CHECK(readFile(fixture.path("part1.fr.srt")) == "unselected subtitles");
        CHECK_FALSE(QFile::exists(fixture.path("part1.nfo")));
        CHECK_FALSE(QFile::exists(fixture.path("part1.en.localcaption")));
    }

    SECTION("unused invalid templates do not block renaming")
    {
        fixture.config.filePattern = "<unknown>";
        fixture.config.directoryPattern = "{invalid}";

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        fixture.checkVideoPaths({"Film CD1.mkv", "Film CD2.mkv"});
    }

    SECTION("invalid templates leave files untouched")
    {
        fixture.config.filePatternMulti = "<titel> CD<partNo>.<extension>";

        CHECK(fixture.rename() == Renamer::RenameError::Error);

        fixture.checkVideoPaths({"part1.mkv", "part10.mkv"});
        CHECK(readFile(fixture.path("part1.mkv")) == "first video");
        CHECK(readFile(fixture.path("part10.mkv")) == "second video");
    }

    SECTION("tracked subtitles")
    {
        auto* first = fixture.track({"part1.en.srt"}, "en");
        auto* second = fixture.track({"part10.de.forced.srt"}, "de", true);
        auto* unrelated = fixture.track({"unrelated.fr.srt"}, "fr");

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        fixture.checkVideoPaths({"Film CD1.mkv", "Film CD2.mkv"});
        fixture.checkSubtitle(first, {"Film CD1.en.srt"}, {"part1.en.srt"});
        fixture.checkSubtitle(second, {"Film CD2.de.forced.srt"}, {"part10.de.forced.srt"});
        fixture.checkSubtitle(unrelated, {"unrelated.fr.srt"}, {"unrelated.fr.srt"});
        CHECK(first->language() == "en");
        CHECK(second->language() == "de");
        CHECK(second->forced());
        CHECK(fixture.movie.subtitles().size() == 3);
    }

    SECTION("dotted video prefixes")
    {
        const bool tracked = GENERATE(false, true);
        writeFile(fixture.path("part1.part2.mkv"), "second video");
        fixture.movie.setFiles(
            {mediaelch::FilePath(fixture.path("part1.mkv")), mediaelch::FilePath(fixture.path("part1.part2.mkv"))});
        Subtitle* second = nullptr;
        if (tracked) {
            second = fixture.track({"part1.part2.en.srt"}, "en");
        } else {
            writeFile(fixture.path("part1.part2.en.srt"), "second subtitles");
        }

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        CHECK(readFile(fixture.path("Film CD2.en.srt"))
              == (tracked ? QByteArray("part1.part2.en.srt") : QByteArray("second subtitles")));
        CHECK_FALSE(QFile::exists(fixture.path("Film CD1.part2.en.srt")));
        if (second) {
            CHECK(second->files() == QStringList{"Film CD2.en.srt"});
        }
    }

    SECTION("paired subtitle files")
    {
        auto* first = fixture.track({"part1.en.idx", "part1.en.sub"}, "en");
        auto* second = fixture.track({"part10.en.idx", "part10.en.sub"}, "en");

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        fixture.checkSubtitle(first, {"Film CD1.en.idx", "Film CD1.en.sub"}, {"part1.en.idx", "part1.en.sub"});
        fixture.checkSubtitle(second, {"Film CD2.en.idx", "Film CD2.en.sub"}, {"part10.en.idx", "part10.en.sub"});
        CHECK(fixture.movie.subtitles().size() == 2);
    }

    SECTION("untracked subtitles")
    {
        writeFile(fixture.path("part1.en.srt"), "first subtitles");
        writeFile(fixture.path("part10.de.forced.srt"), "second subtitles");

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        CHECK(readFile(fixture.path("Film CD1.en.srt")) == "first subtitles");
        CHECK(readFile(fixture.path("Film CD2.de.forced.srt")) == "second subtitles");
        REQUIRE(fixture.movie.subtitles().size() == 2);
        QStringList files;
        for (const auto* subtitle : fixture.movie.subtitles()) {
            files << subtitle->files();
            for (const auto& file : subtitle->files()) {
                CHECK(QFile::exists(fixture.path(file)));
            }
        }
        files.sort();
        CHECK(files == QStringList{"Film CD1.en.srt", "Film CD2.de.forced.srt"});
    }

    SECTION("subtitle destination collision")
    {
        auto* first = fixture.track({"part1.en.srt"}, "en");
        auto* second = fixture.track({"part10.en.srt"}, "en");
        writeFile(fixture.path("Film CD1.en.srt"), "existing subtitles");

        CHECK(fixture.rename() == Renamer::RenameError::Error);

        fixture.checkVideoPaths({"Film CD1.mkv", "Film CD2.mkv"});
        fixture.checkSubtitle(first, {"part1.en.srt"}, {"part1.en.srt"});
        fixture.checkSubtitle(second, {"Film CD2.en.srt"}, {"part10.en.srt"});
        CHECK(readFile(fixture.path("Film CD1.en.srt")) == "existing subtitles");
    }

    SECTION("partial video failure")
    {
        auto* first = fixture.track({"part1.en.srt"}, "en");
        auto* second = fixture.track({"part10.en.srt"}, "en");
        writeFile(fixture.path("Film CD2.mkv"), "existing video");

        CHECK(fixture.rename() == Renamer::RenameError::Error);

        fixture.checkVideoPaths({"Film CD1.mkv", "part10.mkv"});
        fixture.checkSubtitle(first, {"Film CD1.en.srt"}, {"part1.en.srt"});
        fixture.checkSubtitle(second, {"part10.en.srt"}, {"part10.en.srt"});
        CHECK(readFile(fixture.path("Film CD2.mkv")) == "existing video");
    }

    SECTION("preview leaves subtitles unchanged")
    {
        auto* first = fixture.track({"part1.en.srt"}, "en");
        auto* second = fixture.track({"part10.de.forced.srt"}, "de", true);
        fixture.config.dryRun = true;

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        fixture.checkVideoPaths({"part1.mkv", "part10.mkv"});
        fixture.checkSubtitle(first, {"part1.en.srt"}, {"part1.en.srt"});
        fixture.checkSubtitle(second, {"part10.de.forced.srt"}, {"part10.de.forced.srt"});
        CHECK(fixture.movie.subtitles().size() == 2);
        CHECK_FALSE(QFile::exists(fixture.path("Film CD1.mkv")));
        CHECK_FALSE(QFile::exists(fixture.path("Film CD2.mkv")));
        CHECK_FALSE(QFile::exists(fixture.path("Film CD1.en.srt")));
        CHECK_FALSE(QFile::exists(fixture.path("Film CD2.de.forced.srt")));
    }

    SECTION("paired subtitle partial failure")
    {
        auto* first = fixture.track({"part1.en.idx", "part1.en.sub"}, "en");
        writeFile(fixture.path("Film CD1.en.idx"), "existing index");

        CHECK(fixture.rename() == Renamer::RenameError::Error);

        fixture.checkVideoPaths({"Film CD1.mkv", "Film CD2.mkv"});
        fixture.checkSubtitle(first, {"part1.en.idx", "Film CD1.en.sub"}, {"part1.en.idx", "part1.en.sub"});
        CHECK(readFile(fixture.path("Film CD1.en.idx")) == "existing index");
    }

    SECTION("single-file custom subtitle names")
    {
        fixture.movie.setFiles({mediaelch::FilePath(fixture.path("part1.mkv"))});
        auto* subtitle = fixture.track({"custom-captions.srt"}, "en");

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        fixture.checkVideoPaths({"Film.mkv"});
        fixture.checkSubtitle(subtitle, {"Film.en.srt"}, {"custom-captions.srt"});
    }

    SECTION("partly matching subtitle pair")
    {
        fixture.movie.setFiles({mediaelch::FilePath(fixture.path("part1.mkv"))});
        auto* subtitle = fixture.track({"Film.en.idx", "custom-captions.sub"}, "en");

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        fixture.checkVideoPaths({"Film.mkv"});
        fixture.checkSubtitle(subtitle, {"Film.en.idx", "Film.en.sub"}, {"Film.en.idx", "custom-captions.sub"});
    }
}
