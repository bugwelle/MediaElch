#include "test/test_helpers.h"

#include "database/ConcertPersistence.h"
#include "database/Database.h"
#include "database/MoviePersistence.h"
#include "database/MusicPersistence.h"
#include "database/TvShowPersistence.h"
#include "media/NameFormatter.h"
#include "media_center/KodiXml.h"
#include "model/MovieModel.h"
#include "settings/AdvancedSettingsXmlReader.h"
#include "settings/MediaControllerConfiguration.h"
#include "settings/Settings.h"
#include "test/helpers/resource_dir.h"

#include <QFile>
#include <QTemporaryDir>

namespace {

class ControllerSettings : public Settings
{
public:
    ControllerSettings() : Settings(nullptr)
    {
        setAutoLoadStreamDetails(false);
        setDataFiles({DataFile(DataFileType::MovieNfo, "<baseFileName>.nfo", 0)});
        *advanced() = AdvancedSettingsXmlReader::loadFromXml("<advancedsettings/>").first;
    }
};

struct ControllerFixture
{
    ControllerSettings settings;
    Database database{QStringLiteral(":memory:")};
    mediaelch::MoviePersistence movies{database};
    mediaelch::TvShowPersistence shows{database};
    mediaelch::ConcertPersistence concerts{database};
    mediaelch::MusicPersistence music{database};
    mediaelch::KodiXmlSettings kodiSettings{settings};
    MovieModel model{MovieModelConfiguration{settings}};
    std::unique_ptr<KodiXml> center;

    ControllerFixture()
    {
        kodiSettings.init();
        center =
            std::make_unique<KodiXml>(kodiSettings, KodiXml::MediaPersistence{movies, shows, concerts, music}, model);
    }
};

} // namespace

TEST_CASE("Movie controllers use injected configuration", "[controllers][movie]")
{
    ControllerFixture fixture;
    mediaelch::MovieControllerConfiguration config(fixture.settings);

    SECTION("fallback titles use independent cached formatters and follow preference changes")
    {
        ControllerSettings otherSettings;
        fixture.settings.setExcludeWords("LOCALDROP");
        otherSettings.setExcludeWords("KEEP");
        mediaelch::MovieControllerConfiguration otherConfig(otherSettings);
        const std::shared_ptr<const NameFormatter> formatter = config.nameFormatter();
        CHECK(config.nameFormatter() == formatter);
        QTemporaryDir directory;
        REQUIRE(directory.isValid());
        const QString path = directory.filePath("Feature.KEEP.LOCALDROP.mkv");
        Movie first{QStringList{path}};
        Movie second{QStringList{path}};

        CHECK_FALSE(first.controller()->loadData(config, fixture.center.get()));
        CHECK_FALSE(second.controller()->loadData(otherConfig, fixture.center.get()));

        CHECK(first.title() == "Feature KEEP");
        CHECK(second.title() == "Feature LOCALDROP");

        fixture.settings.setExcludeWords("KEEP");
        CHECK_FALSE(first.controller()->loadData(config, fixture.center.get(), true));

        CHECK(first.title() == "Feature LOCALDROP");
        CHECK(config.nameFormatter() != formatter);
        CHECK(formatter->formattedName("Feature.KEEP.LOCALDROP") == "Feature KEEP");
    }

    SECTION("saving respects the automatic stream-loading preference and injected codec mappings")
    {
        REQUIRE(MediaInfoFile::hasMediaInfo());
        QTemporaryDir directory;
        REQUIRE(directory.isValid());
        const QString path = directory.filePath("streams.mkv");
        REQUIRE(QFile::copy(test::resourceDir().filePath("media/streams.mkv"), path));
        *fixture.settings.advanced() = AdvancedSettingsXmlReader::loadFromXml(
            "<advancedsettings><videoCodecs><map from=\"mpeg2\" to=\"custom-video\"/></videoCodecs>"
            "<audioCodecs><map from=\"ac3\" to=\"custom-audio\"/></audioCodecs></advancedsettings>")
                                           .first;
        Movie movie{QStringList{path}};
        movie.setTitle("Stream settings");
        fixture.movies.addMovie(&movie, mediaelch::DirectoryPath(directory.path()));

        REQUIRE(movie.controller()->saveData(config, fixture.center.get()));
        CHECK_FALSE(movie.streamDetailsLoaded());

        fixture.settings.setAutoLoadStreamDetails(true);
        REQUIRE(movie.controller()->saveData(config, fixture.center.get()));

        CHECK(movie.streamDetailsLoaded());
        CHECK(movie.streamDetails()->videoCodec() == "custom-video");
        REQUIRE(movie.streamDetails()->audioDetails().size() == 2);
        CHECK(movie.streamDetails()->audioDetails().at(0).value(StreamDetails::AudioDetails::Codec) == "custom-audio");
    }
}
