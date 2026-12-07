#include "test/test_helpers.h"

#include "file_search/movie/MovieFileSearcher.h"
#include "globals/Manager.h"

#include <QFile>
#include <QFileInfo>
#include <QNetworkProxy>
#include <QPointer>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSettings>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

namespace {

constexpr char worker[] = "File searchers in an isolated profile";

void writeFile(const QDir& library, const QString& name)
{
    const QString path = library.filePath(name);
    REQUIRE(QDir().mkpath(QFileInfo(path).absolutePath()));
    QFile file(path);
    REQUIRE(file.open(QIODevice::WriteOnly));
}

void configureProfile(const QString& profile)
{
    REQUIRE_FALSE(profile.isEmpty());
    QCoreApplication::setOrganizationName("MediaElch");
    QCoreApplication::setApplicationName("MediaElch File Search Test");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, profile + "/config");
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, profile + "/system-config");
    REQUIRE_FALSE(QFile::exists(Settings::applicationDir() + "/advancedsettings.xml"));
    QCoreApplication& application = *QCoreApplication::instance();
    Manager* manager = Manager::instance(&application);
    Settings* settings = &manager->settings();

    REQUIRE(manager->parent() == &application);
    REQUIRE(settings->parent() == &application);
    REQUIRE(manager->children().isEmpty());
    REQUIRE(&Manager::instance(&application)->settings() == settings);
    REQUIRE(settings->settings()->fileName().startsWith(profile + '/'));
    REQUIRE(settings->databaseDir().toString().startsWith(profile + '/'));
    settings->loadSettings();
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 1));
    manager->initialize();

    REQUIRE(manager->parent() == settings->parent());
    REQUIRE(manager->parent() == &application);

    Database* database = manager->database();
    manager->initialize();

    REQUIRE(Manager::instance() == manager);
    REQUIRE(manager->database() == database);

    settings->setAutoLoadStreamDetails(false);
    settings->setDownloadActorImages(false);
}

void scanMovies(mediaelch::MovieFileSearcher& searcher)
{
    bool finished = false;
    const QMetaObject::Connection connection = QObject::connect(
        &searcher, &mediaelch::MovieFileSearcher::finished, &searcher, [&finished]() { finished = true; });

    searcher.reload(true);
    const bool completed = QTest::qWaitFor([&finished]() { return finished; }, 10000);
    QObject::disconnect(connection);
    if (!completed) {
        searcher.abort();
    }
    const QList<QThread*> threads = searcher.findChildren<QThread*>();
    for (QThread* thread : threads) {
        const QPointer<QThread> runningThread(thread);
        REQUIRE(
            QTest::qWaitFor([runningThread]() { return runningThread.isNull() || !runningThread->isRunning(); }, 3000));
    }
    REQUIRE(completed);
}

void checkMovieFilters(const QDir& library)
{
    writeFile(library, "allowed/Keep.scanmovie");
    writeFile(library, "allowed/skip.scanmovie");
    writeFile(library, "allowed/default.mkv");
    writeFile(library, "allowed/blocked-child/Hidden.scanmovie");
    writeFile(library, "blocked-root/Hidden.scanmovie");
    writeFile(library, "allowed/Keep.en.scansub");
    writeFile(library, "allowed/Keep.fr.srt");

    mediaelch::MovieSearchConfig config;
    config.movieFilter.fileGlob = {"*.scanmovie"};
    config.movieFilter.fileExcludes = {QRegularExpression("^skip")};
    config.movieFilter.folderExcludes = {QRegularExpression("^blocked")};
    config.subtitleFilter.fileGlob = {"*.scansub"};
    mediaelch::MoviePersistence persistence(*Manager::instance()->database());
    mediaelch::MovieFileSearcher searcher(persistence, config);
    config.movieFilter.fileGlob = {"*.ignored"};
    const mediaelch::MediaDirectory allowed{mediaelch::DirectoryPath(library.filePath("allowed")), false, true, false};
    const mediaelch::MediaDirectory blocked{
        mediaelch::DirectoryPath(library.filePath("blocked-root")), false, true, false};
    searcher.setMovieDirectories({allowed, blocked});

    scanMovies(searcher);

    const QVector<Movie*> movies = Manager::instance()->movieModel()->movies();
    REQUIRE(movies.size() == 1);
    REQUIRE(movies.first()->files().size() == 1);
    CHECK(movies.first()->files().first().toString() == library.filePath("allowed/Keep.scanmovie"));
    REQUIRE(movies.first()->subtitles().size() == 1);
    CHECK(movies.first()->subtitles().first()->files() == QStringList{"Keep.en.scansub"});
}

void checkConcertFilters(const QDir& library)
{
    writeFile(library, "allowed/Keep.scanconcert");
    writeFile(library, "allowed/skip.scanconcert");
    writeFile(library, "allowed/default.mkv");
    writeFile(library, "allowed/blocked-child/Hidden.scanconcert");
    writeFile(library, "blocked-root/Hidden.scanconcert");
    mediaelch::FileFilter filter({"*.scanconcert"});
    filter.fileExcludes = {QRegularExpression("^skip")};
    filter.folderExcludes = {QRegularExpression("^blocked")};
    mediaelch::ConcertPersistence persistence(*Manager::instance()->database());
    ConcertFileSearcher searcher(persistence, filter);
    filter.fileGlob = {"*.ignored"};
    const mediaelch::MediaDirectory allowed{mediaelch::DirectoryPath(library.filePath("allowed")), false, true, false};
    const mediaelch::MediaDirectory blocked{
        mediaelch::DirectoryPath(library.filePath("blocked-root")), false, true, false};
    searcher.setConcertDirectories({allowed, blocked});

    searcher.reload(true);

    const QVector<Concert*> concerts = Manager::instance()->concertModel()->concerts();
    REQUIRE(concerts.size() == 1);
    REQUIRE(concerts.first()->files().size() == 1);
    CHECK(concerts.first()->files().first().toString() == library.filePath("allowed/Keep.scanconcert"));
}

void checkTvFilters(const QDir& library)
{
    writeFile(library, "allowed/Show/Season 1/Show.S01E01.scantv");
    writeFile(library, "allowed/Show/Season 1/skip.S01E02.scantv");
    writeFile(library, "allowed/Show/Season 1/Show.S01E03.mkv");
    writeFile(library, "allowed/Show/blocked-child/Show.S01E04.scantv");
    writeFile(library, "allowed/blocked-show/Show.S01E01.scantv");
    writeFile(library, "blocked-root/Hidden/Show.S01E01.scantv");
    mediaelch::FileFilter filter({"*.scantv"});
    filter.fileExcludes = {QRegularExpression("^skip")};
    filter.folderExcludes = {QRegularExpression("^blocked")};
    mediaelch::TvShowPersistence persistence(*Manager::instance()->database());
    TvShowFileSearcher searcher(persistence, filter);
    filter.fileGlob = {"*.ignored"};
    const mediaelch::MediaDirectory allowed{mediaelch::DirectoryPath(library.filePath("allowed")), false, true, false};
    const mediaelch::MediaDirectory blocked{
        mediaelch::DirectoryPath(library.filePath("blocked-root")), false, true, false};
    searcher.setTvShowDirectories({allowed, blocked});

    searcher.reload(true);

    const QVector<TvShow*> shows = Manager::instance()->tvShowModel()->tvShows();
    REQUIRE(shows.size() == 1);
    REQUIRE(shows.first()->episodes().size() == 1);
    const TvShowEpisode* episode = shows.first()->episodes().first();
    REQUIRE(episode->files().size() == 1);
    CHECK(episode->files().first().toString() == library.filePath("allowed/Show/Season 1/Show.S01E01.scantv"));
}

void checkMusicFilters(const QDir& library)
{
    writeFile(library, "allowed/Artist/Album/track.flac");
    writeFile(library, "blocked-root/Hidden/Album/track.flac");
    mediaelch::FileFilter filter;
    filter.folderExcludes = {QRegularExpression("^blocked-root$")};
    mediaelch::MusicPersistence persistence(*Manager::instance()->database());
    MusicFileSearcher searcher(persistence, filter);
    filter.folderExcludes.clear();
    const mediaelch::MediaDirectory allowed{mediaelch::DirectoryPath(library.filePath("allowed")), false, true, false};
    const mediaelch::MediaDirectory blocked{
        mediaelch::DirectoryPath(library.filePath("blocked-root")), false, true, false};
    searcher.setMusicDirectories({allowed, blocked});

    searcher.reload(true);

    QSqlQuery query(Manager::instance()->database()->db());
    REQUIRE(query.exec("SELECT dir FROM artists"));
    REQUIRE(query.next());
    CHECK(QString::fromUtf8(query.value(0).toByteArray()) == library.filePath("allowed/Artist"));
    CHECK_FALSE(query.next());
    REQUIRE(query.exec("SELECT dir FROM albums"));
    REQUIRE(query.next());
    CHECK(QString::fromUtf8(query.value(0).toByteArray()) == library.filePath("allowed/Artist/Album"));
    CHECK_FALSE(query.next());
}

void runScenario(const char* scenario)
{
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert("MEDIAELCH_FILE_SEARCH_PROFILE", directory.path());
    environment.insert("MEDIAELCH_FILE_SEARCH_SCENARIO", scenario);
    environment.insert("XDG_DATA_HOME", directory.filePath("data"));
    environment.insert("XDG_CACHE_HOME", directory.filePath("cache"));
    environment.insert("XDG_CONFIG_HOME", directory.filePath("config"));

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

} // namespace

TEST_CASE("File searchers use injected filters", "[ui][file_search]")
{
    SECTION("movies and subtitles")
    {
        runScenario("movies");
    }

    SECTION("concerts")
    {
        runScenario("concerts");
    }

    SECTION("TV shows and episodes")
    {
        runScenario("tv");
    }

    SECTION("music directories")
    {
        runScenario("music");
    }
}

TEST_CASE("File searchers in an isolated profile", "[.file_search_worker]")
{
    const QString profile = qEnvironmentVariable("MEDIAELCH_FILE_SEARCH_PROFILE");
    configureProfile(profile);
    const QDir library(profile + "/library");
    const QString scenario = qEnvironmentVariable("MEDIAELCH_FILE_SEARCH_SCENARIO");
    if (scenario == "movies") {
        checkMovieFilters(library);
    } else if (scenario == "concerts") {
        checkConcertFilters(library);
    } else if (scenario == "tv") {
        checkTvFilters(library);
    } else if (scenario == "music") {
        checkMusicFilters(library);
    } else {
        FAIL("Unknown file search scenario: " << scenario.toStdString());
    }
}
