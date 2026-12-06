#include "scrapers/image/FanartTvConfiguration.h"
#include "scrapers/movie/aebn/AebnConfiguration.h"
#include "scrapers/movie/custom/CustomMovieScraperConfiguration.h"
#include "scrapers/tv_show/custom/CustomTvScraperConfiguration.h"
#include "scrapers/tv_show/imdb/ImdbTv.h"
#include "scrapers/tv_show/omdb/OmdbTv.h"
#include "scrapers/tv_show/omdb/OmdbTvConfiguration.h"
#include "scrapers/tv_show/tmdb/TmdbTv.h"
#include "settings/AdvancedSettingsXmlReader.h"
#include "settings/MetadataConfiguration.h"
#include "test/test_helpers.h"


namespace {
class ScraperSettings : public Settings
{
public:
    ScraperSettings() : Settings(nullptr) {}
    Value value(const Key& key) override { return m_values.value(key); }
    void setValue(const Key& key, const Value& value) override { m_values.insert(key, value); }
    void setDefaultValue(const Key& key, const Value& value) override
    {
        if (!m_values.contains(key)) {
            m_values.insert(key, value);
        }
    }

private:
    QMap<Key, Value> m_values;
};
} // namespace

TEST_CASE("Image and actor preferences follow the injected settings", "[settings][scrapers]")
{
    ScraperSettings settings;
    ScraperSettings otherSettings;
    mediaelch::scraper::FanartTvConfiguration images(settings);
    mediaelch::scraper::AebnConfiguration actors(settings);

    settings.setShowAdultScrapers(false);
    settings.setDownloadActorImages(false);
    otherSettings.setShowAdultScrapers(true);
    otherSettings.setDownloadActorImages(true);

    CHECK_FALSE(images.movieSearchConfiguration().includeAdult());
    CHECK_FALSE(actors.downloadActorImages());

    settings.setShowAdultScrapers(true);
    settings.setDownloadActorImages(true);

    CHECK(images.movieSearchConfiguration().includeAdult());
    CHECK(actors.downloadActorImages());
}


TEST_CASE("Custom scraper preferences use injected settings and stable snapshots", "[settings][scrapers]")
{
    using namespace mediaelch::scraper;
    ScraperSettings settings;
    CustomMovieScraperConfiguration movies(settings);
    TmdbTvConfiguration tmdbConfig(settings);
    ImdbTvConfiguration imdbConfig(settings);
    OmdbTvConfiguration omdbConfig(settings);
    TmdbTv tmdb(tmdbConfig);
    ImdbTv imdb(imdbConfig);
    OmdbTv omdb(omdbConfig);
    CustomTvScraperConfiguration tv(settings, tmdb, imdb, omdb, {}, {});

    movies.setDetailScraperMap({{MovieScraperInfo::Title, "TMDb"}});
    settings.setCustomTvScraperShow({{ShowScraperInfo::Title, TmdbTv::ID}});
    settings.setCustomTvScraperEpisode({{EpisodeScraperInfo::Title, ImdbTv::ID}});
    settings.setValue({"scrapers", "Scrapers/tmdbtv/Language"}, QString("de-DE"));
    tv.scraperForShowDetails = tv.currentShowMapping();
    tv.scraperForEpisodeDetails = tv.currentEpisodeMapping();
    const CustomTvScraperConfiguration::Snapshot snapshot = tv.snapshot();

    settings.setCustomMovieScraper({{MovieScraperInfo::Title, "imdb"}});
    settings.setCustomTvScraperShow({{ShowScraperInfo::Title, ImdbTv::ID}});
    settings.setValue({"scrapers", "Scrapers/tmdbtv/Language"}, QString("fr-FR"));
    tv.scraperForShowDetails = tv.currentShowMapping();

    CHECK(movies.detailScraperMap().value(MovieScraperInfo::Title) == "imdb");
    CHECK(snapshot.scraperForShowDetails.value(ShowScraperInfo::Title) == TmdbTv::ID);
    CHECK(snapshot.scraperForEpisodeDetails.value(EpisodeScraperInfo::Title) == ImdbTv::ID);
    CHECK(snapshot.locales.value(TmdbTv::ID).toString() == "de-DE");
    CHECK(tv.snapshot().locales.value(TmdbTv::ID).toString() == "fr-FR");
    CHECK(snapshot.scraperForId(TmdbTv::ID) == &tmdb);
    CHECK(snapshot.scraperForId(ImdbTv::ID) == &imdb);
    CHECK(snapshot.scraperForId(OmdbTv::ID) == &omdb);
}

TEST_CASE("Metadata mappings are captured independently for each operation", "[settings][scrapers]")
{
    ScraperSettings settings;
    *settings.advanced() = AdvancedSettingsXmlReader::loadFromXml(
        "<advancedsettings><genres><map from=\"old\" to=\"first\"/></genres></advancedsettings>")
                               .first;
    mediaelch::MetadataConfiguration config(settings);
    const mediaelch::MetadataMappings first = config.mappings();

    *settings.advanced() = AdvancedSettingsXmlReader::loadFromXml(
        "<advancedsettings><genres><map from=\"old\" to=\"second\"/></genres></advancedsettings>")
                               .first;
    const mediaelch::MetadataMappings second = config.mappings();

    CHECK(first.genres.value("old") == "first");
    CHECK(second.genres.value("old") == "second");
}
