#include "test/test_helpers.h"

#include "globals/Manager.h"
#include "renamer/EpisodeRenamer.h"
#include "settings/RenamingConfiguration.h"
#include "ui/renamer/TvShowRenamerDialog.h"

#include <QCoreApplication>
#include <QFile>
#include <QNetworkProxy>
#include <QProcess>
#include <QSettings>
#include <QSqlQuery>
#include <QTableWidget>
#include <QTemporaryDir>

namespace {

constexpr auto worker = "Episode renamer in an isolated profile";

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

void checkPaths(const TvShowEpisode& episode, const QStringList& expected)
{
    QStringList actual;
    for (const auto& file : episode.files()) {
        actual << file.toString();
        CHECK(QFile::exists(file.toString()));
    }
    CHECK(actual == expected);

    QSqlQuery query(Manager::instance()->database()->db());
    query.prepare("SELECT file FROM episodeFiles WHERE idEpisode=:id ORDER BY idFile");
    query.bindValue(":id", episode.databaseId().toInt());
    REQUIRE(query.exec());

    QStringList stored;
    while (query.next()) {
        stored << QString::fromUtf8(query.value(0).toByteArray());
    }
    CHECK(stored == expected);
}

QVector<QStringList> results(RenamerDialog& dialog)
{
    auto* table = dialog.findChild<QTableWidget*>("resultsTable");
    REQUIRE(table);

    QVector<QStringList> rows;
    for (int row = 0; row < table->rowCount(); ++row) {
        rows.append({table->item(row, 0)->text(), table->item(row, 1)->text(), table->item(row, 2)->text()});
    }
    return rows;
}

struct EpisodeFixture
{
    QTemporaryDir library;
    TvShow show{mediaelch::DirectoryPath(library.path())};
    TvShowEpisode episode;
    mediaelch::TvShowPersistence persistence{*Manager::instance()->database()};
    mediaelch::RenamingConfiguration renaming{*Settings::instance()};
    TvShowRenamerDialog dialog{renaming};
    RenamerConfig config;

    EpisodeFixture()
    {
        REQUIRE(library.isValid());
        writeFile(path("original.mkv"), "episode video");

        show.setTitle("Example Show");
        episode.setShow(&show);
        episode.setSeason(SeasonNumber(1));
        episode.setEpisode(EpisodeNumber(2));
        episode.setTitle("Pilot");
        episode.setFiles({mediaelch::FilePath(path("original.mkv"))});
        show.addEpisode(&episode);

        persistence.add(&show, show.dir());
        persistence.add(&episode, show.dir(), show.databaseId());
        REQUIRE(episode.databaseId().isValid());

        config = dialog.configuration();
        config.renameFiles = true;
        config.filePattern = "S<season>E<episode> - <title>.<extension>";
        config.filePatternMulti = "S<season>E<episode> - <title> - Part <partNo>.<extension>";
        config.directoryPattern = "Season <season>";
    }

    QString path(const QString& name) const { return library.filePath(name); }

    Renamer::RenameError rename()
    {
        EpisodeRenamer renamer(config, &dialog);
        QVector<TvShowEpisode*> renamed;
        return renamer.renameEpisode(episode, renamed);
    }
};

} // namespace

TEST_CASE("Episode renaming preserves files and persistent paths", "[ui][renamer][episode]")
{
    const auto section = GENERATE("preview matches execution",
        "destination collision",
        "partial multipart failure",
        "multipart subtitles with shared prefixes",
        "season move collision",
        "sidecars follow season moves",
        "multi-episode files",
        "sidecar collision",
        "season moves without renaming",
        "season moves preserve subtitles of other episodes",
        "season directory creation failure",
        "unchanged filename",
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

TEST_CASE("Episode renamer in an isolated profile", "[.episode-renamer-worker]")
{
    configureProfile();
    EpisodeFixture fixture;
    const auto renamedVideo = fixture.path("S01E02 - Pilot.mkv");

    SECTION("empty subtitle filters")
    {
        writeFile(fixture.path("original.eng.srt"), "unselected subtitles");
        fixture.config.subtitleFilters.fileGlob.clear();

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        checkPaths(fixture.episode, {renamedVideo});
        CHECK(readFile(fixture.path("original.eng.srt")) == "unselected subtitles");
        CHECK_FALSE(QFile::exists(fixture.path("S01E02 - Pilot.eng.srt")));
    }

    SECTION("injected filters and naming rules")
    {
        writeFile(fixture.path("original.en.localcaption"), "custom subtitles");
        writeFile(fixture.path("original.fr.srt"), "unselected subtitles");
        writeFile(fixture.path("original.nfo"), "episode metadata");
        writeFile(fixture.path("original-thumb.jpg"), "thumbnail");
        fixture.config.subtitleFilters = mediaelch::FileFilter({"*.localcaption"});
        fixture.config.dataFiles[DataFileType::TvShowEpisodeNfo] = {
            DataFile(DataFileType::TvShowEpisodeNfo, "<baseFileName>.metadata.nfo", 0)};
        fixture.config.dataFiles[DataFileType::TvShowEpisodeThumb] = {
            DataFile(DataFileType::TvShowEpisodeThumb, "<baseFileName>.preview.jpg", 0)};

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        CHECK(readFile(fixture.path("S01E02 - Pilot.metadata.nfo")) == "episode metadata");
        CHECK(readFile(fixture.path("S01E02 - Pilot.preview.jpg")) == "thumbnail");
        CHECK(readFile(fixture.path("S01E02 - Pilot.en.localcaption")) == "custom subtitles");
        CHECK(readFile(fixture.path("original.fr.srt")) == "unselected subtitles");
        CHECK_FALSE(QFile::exists(fixture.path("original.nfo")));
        CHECK_FALSE(QFile::exists(fixture.path("original-thumb.jpg")));
    }

    SECTION("preview matches execution")
    {
        writeFile(fixture.path("original.eng.srt"), "subtitle");
        writeFile(fixture.path("original.nfo"), "episode metadata");
        writeFile(fixture.path("original-thumb.jpg"), "thumbnail");
        fixture.config.renameDirectories = true;
        fixture.config.dryRun = true;

        REQUIRE(fixture.rename() == Renamer::RenameError::None);
        const auto preview = results(fixture.dialog);
        REQUIRE(preview.size() == 9);
        CHECK(preview.contains({"Rename", "original.mkv", "S01E02 - Pilot.mkv"}));
        CHECK(preview.contains({"Move", "S01E02 - Pilot.eng.srt", "Season 01"}));

        checkPaths(fixture.episode, {fixture.path("original.mkv")});
        CHECK(readFile(fixture.path("original.eng.srt")) == "subtitle");
        CHECK(readFile(fixture.path("original.nfo")) == "episode metadata");
        CHECK(readFile(fixture.path("original-thumb.jpg")) == "thumbnail");
        CHECK_FALSE(QFile::exists(renamedVideo));
        CHECK_FALSE(QDir(fixture.path("Season 01")).exists());

        fixture.dialog.findChild<QTableWidget*>("resultsTable")->setRowCount(0);
        fixture.config.dryRun = false;

        REQUIRE(fixture.rename() == Renamer::RenameError::None);
        CHECK(results(fixture.dialog) == preview);
        checkPaths(fixture.episode, {fixture.path("Season 01/S01E02 - Pilot.mkv")});
        CHECK(readFile(fixture.path("Season 01/S01E02 - Pilot.mkv")) == "episode video");
    }

    SECTION("destination collision")
    {
        writeFile(renamedVideo, "existing video");
        writeFile(fixture.path("original.eng.srt"), "subtitle");
        writeFile(fixture.path("original.nfo"), "episode metadata");
        writeFile(fixture.path("original-thumb.jpg"), "thumbnail");

        CHECK(fixture.rename() == Renamer::RenameError::Error);

        checkPaths(fixture.episode, {fixture.path("original.mkv")});
        CHECK(readFile(fixture.path("original.mkv")) == "episode video");
        CHECK(readFile(renamedVideo) == "existing video");
        CHECK(readFile(fixture.path("original.eng.srt")) == "subtitle");
        CHECK(readFile(fixture.path("original.nfo")) == "episode metadata");
        CHECK(readFile(fixture.path("original-thumb.jpg")) == "thumbnail");
    }

    SECTION("partial multipart failure")
    {
        writeFile(fixture.path("part2.mkv"), "second part");
        writeFile(fixture.path("S01E02 - Pilot - Part 2.mkv"), "existing video");
        fixture.episode.setFiles(
            {mediaelch::FilePath(fixture.path("original.mkv")), mediaelch::FilePath(fixture.path("part2.mkv"))});
        fixture.persistence.update(&fixture.episode);

        CHECK(fixture.rename() == Renamer::RenameError::Error);

        checkPaths(fixture.episode, {fixture.path("S01E02 - Pilot - Part 1.mkv"), fixture.path("part2.mkv")});
        CHECK_FALSE(QFile::exists(fixture.path("original.mkv")));
        CHECK(readFile(fixture.path("S01E02 - Pilot - Part 1.mkv")) == "episode video");
        CHECK(readFile(fixture.path("part2.mkv")) == "second part");
        CHECK(readFile(fixture.path("S01E02 - Pilot - Part 2.mkv")) == "existing video");
    }

    SECTION("multipart subtitles with shared prefixes")
    {
        const QString secondBase = GENERATE(QString("original2"), QString("original.part2"));
        writeFile(fixture.path(secondBase + ".mkv"), "second video");
        writeFile(fixture.path("original.eng.srt"), "first subtitles");
        writeFile(fixture.path(secondBase + ".eng.srt"), "second subtitles");
        fixture.episode.setFiles({mediaelch::FilePath(fixture.path("original.mkv")),
            mediaelch::FilePath(fixture.path(secondBase + ".mkv"))});
        fixture.config.renameDirectories = true;

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        CHECK(readFile(fixture.path("Season 01/S01E02 - Pilot - Part 1.eng.srt")) == "first subtitles");
        CHECK(readFile(fixture.path("Season 01/S01E02 - Pilot - Part 2.eng.srt")) == "second subtitles");
    }

    SECTION("season move collision")
    {
        REQUIRE(QDir(fixture.library.path()).mkdir("Season 01"));
        writeFile(fixture.path("Season 01/original.mkv"), "existing video");
        fixture.config.renameFiles = false;
        fixture.config.renameDirectories = true;

        CHECK(fixture.rename() == Renamer::RenameError::Error);

        checkPaths(fixture.episode, {fixture.path("original.mkv")});
        CHECK(readFile(fixture.path("original.mkv")) == "episode video");
        CHECK(readFile(fixture.path("Season 01/original.mkv")) == "existing video");
    }

    SECTION("sidecars follow season moves")
    {
        writeFile(fixture.path("original.eng.srt"), "English subtitles");
        writeFile(fixture.path("original.deu.forced.srt"), "German subtitles");
        writeFile(fixture.path("original.nfo"), "episode metadata");
        writeFile(fixture.path("original-thumb.jpg"), "thumbnail");
        writeFile(fixture.path("other.eng.srt"), "unrelated subtitles");
        fixture.config.renameDirectories = true;

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        checkPaths(fixture.episode, {fixture.path("Season 01/S01E02 - Pilot.mkv")});
        CHECK(readFile(fixture.path("Season 01/S01E02 - Pilot.eng.srt")) == "English subtitles");
        CHECK(readFile(fixture.path("Season 01/S01E02 - Pilot.deu.forced.srt")) == "German subtitles");
        CHECK(readFile(fixture.path("Season 01/S01E02 - Pilot.nfo")) == "episode metadata");
        CHECK(readFile(fixture.path("Season 01/S01E02 - Pilot-thumb.jpg")) == "thumbnail");
        CHECK(readFile(fixture.path("other.eng.srt")) == "unrelated subtitles");

        for (const auto* name :
            {"original.mkv", "original.eng.srt", "original.deu.forced.srt", "original.nfo", "original-thumb.jpg"}) {
            CAPTURE(name);
            CHECK_FALSE(QFile::exists(fixture.path(name)));
        }
    }

    SECTION("multi-episode files")
    {
        TvShowEpisode second;
        second.setShow(&fixture.show);
        second.setSeason(SeasonNumber(1));
        second.setEpisode(EpisodeNumber(10));
        second.setTitle("Pilot");
        second.setFiles(fixture.episode.files());
        fixture.show.addEpisode(&second);
        fixture.persistence.add(&second, fixture.show.dir(), fixture.show.databaseId());

        // Deliberately start with episode 10: the filename should still sort episode numbers.
        EpisodeRenamer renamer(fixture.config, &fixture.dialog);
        QVector<TvShowEpisode*> renamed;

        REQUIRE(renamer.renameEpisode(second, renamed) == Renamer::RenameError::None);

        REQUIRE(renamed.size() == 2);
        CHECK(renamed.contains(&fixture.episode));
        CHECK(renamed.contains(&second));
        const auto expected = fixture.path("S01E02-10 - Pilot.mkv");
        checkPaths(fixture.episode, {expected});
        checkPaths(second, {expected});
        CHECK(readFile(expected) == "episode video");
    }

    SECTION("sidecar collision")
    {
        const auto suffix = GENERATE(".nfo", "-thumb.jpg", ".eng.srt");
        CAPTURE(suffix);
        const auto original = fixture.path(QString("original") + suffix);
        const auto destination = fixture.path(QString("S01E02 - Pilot") + suffix);
        writeFile(original, "original sidecar");
        writeFile(destination, "existing sidecar");

        CHECK(fixture.rename() == Renamer::RenameError::Error);

        checkPaths(fixture.episode, {renamedVideo});
        CHECK(readFile(original) == "original sidecar");
        CHECK(readFile(destination) == "existing sidecar");
    }

    SECTION("season moves without renaming")
    {
        writeFile(fixture.path("original.eng.srt"), "subtitle");
        writeFile(fixture.path("original.nfo"), "episode metadata");
        writeFile(fixture.path("original-thumb.jpg"), "thumbnail");
        fixture.config.renameFiles = false;
        fixture.config.renameDirectories = true;

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        checkPaths(fixture.episode, {fixture.path("Season 01/original.mkv")});
        CHECK(readFile(fixture.path("Season 01/original.eng.srt")) == "subtitle");
        CHECK(readFile(fixture.path("Season 01/original.nfo")) == "episode metadata");
        CHECK(readFile(fixture.path("Season 01/original-thumb.jpg")) == "thumbnail");
    }

    SECTION("season moves preserve subtitles of other episodes")
    {
        fixture.config.renameFiles = GENERATE(false, true);
        fixture.config.renameDirectories = true;
        writeFile(fixture.path("original.eng.srt"), "episode subtitles");
        writeFile(fixture.path("original2.eng.srt"), "other episode subtitles");

        REQUIRE(fixture.rename() == Renamer::RenameError::None);

        const QString base = fixture.config.renameFiles ? "S01E02 - Pilot" : "original";
        checkPaths(fixture.episode, {fixture.path("Season 01/" + base + ".mkv")});
        CHECK(readFile(fixture.path("Season 01/" + base + ".eng.srt")) == "episode subtitles");
        CHECK(readFile(fixture.path("original2.eng.srt")) == "other episode subtitles");
        CHECK_FALSE(QFile::exists(fixture.path("Season 01/original2.eng.srt")));
        CHECK_FALSE(QFile::exists(fixture.path("Season 01/S01E02 - Pilot2.eng.srt")));
    }

    SECTION("season directory creation failure")
    {
        writeFile(fixture.path("Season 01"), "blocking file");
        fixture.config.renameFiles = false;
        fixture.config.renameDirectories = true;

        CHECK(fixture.rename() == Renamer::RenameError::Error);

        checkPaths(fixture.episode, {fixture.path("original.mkv")});
        CHECK(readFile(fixture.path("original.mkv")) == "episode video");
        CHECK(readFile(fixture.path("Season 01")) == "blocking file");
    }

    SECTION("unchanged filename")
    {
        fixture.config.filePattern = "original.<extension>";

        CHECK(fixture.rename() == Renamer::RenameError::None);

        checkPaths(fixture.episode, {fixture.path("original.mkv")});
        CHECK(readFile(fixture.path("original.mkv")) == "episode video");
        CHECK(results(fixture.dialog).isEmpty());
    }
}
