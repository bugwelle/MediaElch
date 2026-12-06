#include "scrapers/tv_show/custom/CustomTvScraperConfiguration.h"

#include "scrapers/tv_show/custom/CustomTvScraper.h"
#include "scrapers/tv_show/imdb/ImdbTv.h"
#include "scrapers/tv_show/omdb/OmdbTv.h"
#include "scrapers/tv_show/tmdb/TmdbTv.h"

namespace mediaelch {
namespace scraper {

CustomTvScraperConfiguration::CustomTvScraperConfiguration(Settings& settings,
    TmdbTv& _tmdbTv,
    ImdbTv& _imdbTv,
    OmdbTv& _omdbTv,
    CustomTvScraperConfiguration::ScraperForShowDetails _scraperForShowDetails,
    CustomTvScraperConfiguration::ScraperForEpisodeDetails _scraperForEpisodeDetails) :
    ScraperConfiguration(CustomTvScraper::ID, settings),
    m_settings{settings},
    tmdbTv{&_tmdbTv},
    imdbTv{&_imdbTv},
    omdbTv{&_omdbTv},
    scraperForShowDetails{std::move(_scraperForShowDetails)},
    scraperForEpisodeDetails{std::move(_scraperForEpisodeDetails)}
{
    Q_UNUSED(m_settings);
}

TvScraper* CustomTvScraperConfiguration::Snapshot::scraperForId(const QString& id) const
{
    if (id == TmdbTv::ID) {
        return tmdbTv;
    }
    if (id == ImdbTv::ID) {
        return imdbTv;
    }
    if (id == OmdbTv::ID) {
        return omdbTv;
    }
    return nullptr;
}
TvScraper* CustomTvScraperConfiguration::scraperForId(const QString& id) const
{
    return Snapshot{tmdbTv, imdbTv, omdbTv, {}, {}, {}}.scraperForId(id);
}

CustomTvScraperConfiguration::Snapshot CustomTvScraperConfiguration::snapshot()
{
    Snapshot result{tmdbTv, imdbTv, omdbTv, scraperForShowDetails, scraperForEpisodeDetails, {}};
    for (const QString& id : CustomTvScraper::supportedScraperIds()) {
        result.locales.insert(
            id, m_settings.value({"scrapers", QStringLiteral("Scrapers/%1/Language").arg(id)}).toString());
    }
    return result;
}

CustomTvScraperConfiguration::ScraperForShowDetails CustomTvScraperConfiguration::currentShowMapping() const
{
    return m_settings.customTvScraperShow();
}

CustomTvScraperConfiguration::ScraperForEpisodeDetails CustomTvScraperConfiguration::currentEpisodeMapping() const
{
    return m_settings.customTvScraperEpisode();
}

void CustomTvScraperConfiguration::init()
{
    // TODO
}

} // namespace scraper
} // namespace mediaelch
