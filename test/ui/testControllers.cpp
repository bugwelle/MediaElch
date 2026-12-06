#include "test/test_helpers.h"

#include "globals/Manager.h"
#include "scrapers/movie/MovieScraper.h"

#include <QFile>
#include <QImage>
#include <QNetworkProxy>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

namespace {

constexpr char worker[] = "Controllers in an isolated profile";

class DelayedMovieJob : public mediaelch::scraper::MovieScrapeJob
{
public:
    using MovieScrapeJob::MovieScrapeJob;
    void complete(const QString& thumbnail)
    {
        movie().setTitle("Same title");
        movie().setOriginalTitle("Same title");
        movie().setOverview("Full plot");
        Actor actor;
        actor.name = "Actor";
        actor.thumb = thumbnail;
        movie().addActor(actor);
        emitFinished();
    }

private:
    void doStart() override {}
};

class DelayedMovieScraper : public mediaelch::scraper::MovieScraper
{
public:
    DelayedMovieScraper()
    {
        m_meta.identifier = "controller.fixture";
        m_meta.supportedDetails = {MovieScraperInfo::Title, MovieScraperInfo::Outline, MovieScraperInfo::Actors};
    }
    const ScraperMeta& meta() const override { return m_meta; }
    void initialize() override {}
    bool isInitialized() const override { return true; }
    void changeLanguage(mediaelch::Locale) override {}
    QSet<MovieScraperInfo> scraperNativelySupports() override { return m_meta.supportedDetails; }
    mediaelch::scraper::MovieSearchJob* search(mediaelch::scraper::MovieSearchJob::Config) override { return nullptr; }
    DelayedMovieJob* loadMovie(mediaelch::scraper::MovieScrapeJob::Config config) override
    {
        job = new DelayedMovieJob(std::move(config), this);
        return job;
    }
    DelayedMovieJob* job = nullptr;

private:
    ScraperMeta m_meta;
};

void configureProfile(const QString& profile)
{
    REQUIRE_FALSE(profile.isEmpty());
    QCoreApplication::setOrganizationName("MediaElch");
    QCoreApplication::setApplicationName("MediaElch Controller Test");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, profile + "/config");
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, profile + "/system-config");
    REQUIRE_FALSE(QFile::exists(Settings::applicationDir() + "/advancedsettings.xml"));
    Settings* settings = Settings::instance();
    REQUIRE(settings->settings()->fileName().startsWith(profile + '/'));
    REQUIRE(settings->databaseDir().toString().startsWith(profile + '/'));
    settings->loadSettings();
    settings->setAutoLoadStreamDetails(false);
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 1));
}

void checkMovieOptions(const QString& profile)
{
    Settings* settings = Settings::instance();
    settings->setUsePlotForOutline(true);
    settings->setIgnoreDuplicateOriginalTitle(true);
    settings->setDownloadActorImages(false);
    QImage image(8, 8, QImage::Format_RGB32);
    image.fill(Qt::red);
    const QString thumbnail = profile + "/actor.png";
    REQUIRE(image.save(thumbnail));
    Movie movie;
    DelayedMovieScraper scraper;
    QSignalSpy finished(movie.controller(), &MovieController::sigLoadDone);

    movie.controller()->loadData(Manager::instance()->movieControllerConfiguration(),
        {{&scraper, mediaelch::scraper::MovieIdentifier("fixture")}},
        mediaelch::Locale::English,
        scraper.meta().supportedDetails);
    REQUIRE(scraper.job != nullptr);
    settings->setUsePlotForOutline(false);
    settings->setIgnoreDuplicateOriginalTitle(false);
    settings->setDownloadActorImages(true);
    scraper.job->complete(QUrl::fromLocalFile(thumbnail).toString());
    REQUIRE(QTest::qWaitFor([&finished]() { return !finished.isEmpty(); }, 3000));

    CHECK(movie.title() == "Same title");
    CHECK(movie.originalTitle().isEmpty());
    CHECK(movie.outline() == "Full plot");
    REQUIRE(movie.actors().size() == 1);
    const Actor* actor = *movie.actors().begin();
    CHECK(actor->image.isEmpty());
}

void runScenario(const char* scenario)
{
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert("MEDIAELCH_CONTROLLER_PROFILE", directory.path());
    environment.insert("MEDIAELCH_CONTROLLER_SCENARIO", scenario);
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

TEST_CASE("Movie controllers retain scrape options until completion", "[ui][controllers]")
{
    runScenario("movie");
}

TEST_CASE("Controllers in an isolated profile", "[.controller_worker]")
{
    const QString profile = qEnvironmentVariable("MEDIAELCH_CONTROLLER_PROFILE");
    configureProfile(profile);
    const QString scenario = qEnvironmentVariable("MEDIAELCH_CONTROLLER_SCENARIO");
    REQUIRE(scenario == "movie");
    checkMovieOptions(profile);
}
