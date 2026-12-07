#include "test/test_helpers.h"

#include "globals/Manager.h"
#include "renamer/ConcertRenamer.h"
#include "settings/RenamingConfiguration.h"
#include "ui/renamer/ConcertRenamerDialog.h"

#include <QFile>
#include <QNetworkProxy>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSettings>
#include <QTemporaryDir>

namespace {

constexpr char worker[] = "Concert renaming in an isolated profile";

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

TEST_CASE("Concert renaming uses injected configuration", "[ui][renamer][concert]")
{
    const bool emptyFilters = GENERATE(false, true);
    CAPTURE(emptyFilters);
    QTemporaryDir profile;
    REQUIRE(profile.isValid());
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert("MEDIAELCH_RENAMER_PROFILE", profile.path());
    environment.insert("MEDIAELCH_EMPTY_SUBTITLE_FILTERS", emptyFilters ? "1" : "0");
    environment.insert("XDG_DATA_HOME", profile.filePath("data"));
    environment.insert("XDG_CACHE_HOME", profile.filePath("cache"));
    environment.insert("XDG_CONFIG_HOME", profile.filePath("config"));
    QProcess process;
    process.setProcessEnvironment(environment);
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.start(QCoreApplication::applicationFilePath(), {QLatin1String(worker), "--warn", "NoTests"});
    REQUIRE(process.waitForStarted());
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

TEST_CASE("Concert renaming in an isolated profile", "[.concert-renamer-worker]")
{
    const QString profile = qEnvironmentVariable("MEDIAELCH_RENAMER_PROFILE");
    REQUIRE_FALSE(profile.isEmpty());
    QCoreApplication::setOrganizationName("MediaElch");
    QCoreApplication::setApplicationName("MediaElch Concert Renamer Test");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, profile + "/config");
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, profile + "/system-config");
    REQUIRE_FALSE(QFile::exists(Settings::applicationDir() + "/advancedsettings.xml"));
    Settings* settings = &Manager::instance(QCoreApplication::instance())->settings();
    REQUIRE(settings->settings()->fileName().startsWith(profile + '/'));
    REQUIRE(settings->databaseDir().toString().startsWith(profile + '/'));
    settings->loadSettings();
    Manager::instance()->initialize();
    settings->setAutoLoadStreamDetails(false);
    settings->setDataFiles({DataFile(DataFileType::ConcertNfo, "<baseFileName>.nfo", 0)});
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 1));
    QTemporaryDir library;
    REQUIRE(library.isValid());
    writeFile(library.filePath("original.mkv"), "concert video");
    writeFile(library.filePath("original.nfo"), "concert metadata");
    writeFile(library.filePath("original.en.localcaption"), "custom subtitles");
    writeFile(library.filePath("original.fr.srt"), "unselected subtitles");
    Concert concert{mediaelch::FileList{mediaelch::FilePath(library.filePath("original.mkv"))}};
    concert.setTitle("Gig");
    mediaelch::ConcertPersistence persistence(*Manager::instance()->database());
    persistence.add(&concert, mediaelch::DirectoryPath(library.path()));
    mediaelch::RenamingConfiguration renaming{*Settings::instance()};
    ConcertRenamerDialog dialog{renaming};
    RenamerConfig config = dialog.configuration();
    config.renameFiles = true;
    config.filePattern = "<title>.<extension>";
    const bool emptyFilters = qEnvironmentVariable("MEDIAELCH_EMPTY_SUBTITLE_FILTERS") == "1";
    config.subtitleFilters = mediaelch::FileFilter(emptyFilters ? QStringList{} : QStringList{"*.localcaption"});
    config.dataFiles[DataFileType::ConcertNfo] = {DataFile(DataFileType::ConcertNfo, "<baseFileName>.metadata.nfo", 0)};
    config.dryRun = true;
    ConcertRenamer preview(config, &dialog);

    REQUIRE(preview.renameConcert(concert) == Renamer::RenameError::None);

    CHECK(readFile(library.filePath("original.mkv")) == "concert video");
    CHECK(readFile(library.filePath("original.nfo")) == "concert metadata");
    CHECK_FALSE(QFile::exists(library.filePath("Gig.mkv")));

    config.dryRun = false;
    ConcertRenamer renamer(config, &dialog);
    config.dataFiles.clear();
    config.subtitleFilters.fileGlob = {"*.ignored"};

    REQUIRE(renamer.renameConcert(concert) == Renamer::RenameError::None);

    CHECK(readFile(library.filePath("Gig.mkv")) == "concert video");
    CHECK(readFile(library.filePath("Gig.metadata.nfo")) == "concert metadata");
    CHECK(readFile(library.filePath("original.fr.srt")) == "unselected subtitles");
    CHECK(readFile(library.filePath(emptyFilters ? "original.en.localcaption" : "Gig.en.localcaption"))
          == "custom subtitles");
    CHECK_FALSE(QFile::exists(library.filePath("original.mkv")));
    CHECK_FALSE(QFile::exists(library.filePath("original.nfo")));
}
