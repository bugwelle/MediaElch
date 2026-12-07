#include "test/test_helpers.h"

#include "data/music/Album.h"
#include "data/music/Artist.h"
#include "globals/Manager.h"

#include <QCoreApplication>
#include <QFile>
#include <QNetworkProxy>
#include <QProcess>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>

namespace {
constexpr auto worker = "Album booklet retry in an isolated profile";
}

TEST_CASE("Failed album booklet saves retain edits for retry", "[ui][album][booklet]")
{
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
    process.start(QCoreApplication::applicationFilePath(), {worker, "--warn", "NoTests"});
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

TEST_CASE("Album booklet retry in an isolated profile", "[.album-booklet-worker]")
{
    const QString profile = qEnvironmentVariable("MEDIAELCH_UI_PROFILE");
    REQUIRE_FALSE(profile.isEmpty());
    QCoreApplication::setOrganizationName("MediaElch");
    QCoreApplication::setApplicationName("MediaElch Booklet Test");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, profile + "/config");
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, profile + "/system-config");
    REQUIRE_FALSE(QFile::exists(Settings::applicationDir() + "/advancedsettings.xml"));
    auto* settings = &Manager::instance(QCoreApplication::instance())->settings();
    REQUIRE(settings->settings()->fileName().startsWith(profile + '/'));
    REQUIRE(settings->databaseDir().toString().startsWith(profile + '/'));
    settings->loadSettings();
    Manager::instance()->initialize();
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 1));

    QTemporaryDir library;
    REQUIRE(library.isValid());
    const mediaelch::DirectoryPath root(library.path());
    Artist artist{root};
    Album album{root.subDir("album")};
    album.setArtistObj(&artist);
    mediaelch::MusicPersistence persistence{*Manager::instance()->database()};
    persistence.add(&artist, root);
    persistence.add(&album, root);
    REQUIRE(album.databaseId().isValid());
    REQUIRE(QDir().mkpath(album.path().subDir("booklet").toString()));
    const QDir booklet(album.path().subDir("booklet").toString());
    REQUIRE(booklet.mkdir("booklet01.jpg"));
    auto* image = new Image;
    image->setRawData("pending booklet image");
    album.bookletModel()->addImage(image);
    album.setTitle("Edited album");
    QSignalSpy saved(album.controller(), &AlbumController::sigSaved);
    auto* center = Manager::instance()->mediaCenterInterface();

    CHECK_FALSE(album.controller()->saveData(center));

    CHECK(saved.isEmpty());
    CHECK(album.hasChanged());
    CHECK(album.bookletModel()->hasChanged());
    REQUIRE(album.bookletModel()->rowCount() == 1);
    CHECK(album.bookletModel()->image(0)->rawData() == "pending booklet image");

    REQUIRE(booklet.rmdir("booklet01.jpg"));

    REQUIRE(album.controller()->saveData(center));

    CHECK(saved.size() == 1);
    CHECK_FALSE(album.hasChanged());
    CHECK(album.bookletModel()->rowCount() == 0);
    QFile result(booklet.filePath("booklet01.jpg"));
    REQUIRE(result.open(QIODevice::ReadOnly));
    CHECK(result.readAll() == "pending booklet image");
}
