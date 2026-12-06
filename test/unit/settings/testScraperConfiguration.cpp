#include "test/test_helpers.h"

#include "scrapers/image/FanartTvConfiguration.h"
#include "scrapers/movie/aebn/AebnConfiguration.h"

namespace {
class ScraperSettings : public Settings
{
public:
    ScraperSettings() : Settings(nullptr) {}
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
