#include "TvShowUpdater.h"

#include "data/tv_show/TvShow.h"
#include "database/TvShowPersistence.h"
#include "globals/Helper.h"
#include "globals/Manager.h"
#include "globals/MessageIds.h"
#include "log/Log.h"
#include "scrapers/tv_show/tmdb/TmdbTv.h"
#include "ui/notifications/NotificationBox.h"

#include <QBuffer>

using namespace mediaelch;

TvShowUpdater::TvShowUpdater(scraper::TmdbTv& tmdb, scraper::TmdbTvConfiguration& config, QObject* parent) :
    QObject(parent), m_tmdb{&tmdb}, m_config{config}
{
}

void TvShowUpdater::updateShow(TvShow* show, bool force)
{
    using namespace mediaelch;
    if (!show->tmdbId().isValid() || (m_updatedShows.contains(show) && !force)) {
        return;
    }

    m_updatedShows.append(show);

    auto* box = NotificationBox::instance();
    const int value = box->value(Constants::TvShowUpdaterProgressMessageId);
    const int maxValue = box->maxValue(Constants::TvShowUpdaterProgressMessageId);
    box->progressBarProgress(value, maxValue + 1, Constants::TvShowUpdaterProgressMessageId);
    box->showProgressBar(tr("Updating TV Shows"), Constants::TvShowUpdaterProgressMessageId, true);

    const Locale locale = m_config.language();
    scraper::ShowIdentifier id(show->tmdbId());
    scraper::SeasonScrapeJob::Config config{id, locale, {}, SeasonOrder::Aired, m_tmdb->meta().supportedEpisodeDetails};
    auto* scrapeJob = m_tmdb->loadSeasons(config);

    const MetadataMappings mappings = m_config.metadataMappings();

    // Fill database with missing episodes.
    connect(
        scrapeJob, &scraper::SeasonScrapeJob::loadFinished, this, [show, box, mappings](scraper::SeasonScrapeJob* job) {
            job->deleteLater();
            box->hideProgressBar(Constants::TvShowUpdaterProgressMessageId);
            show->clearMissingEpisodes();

            const auto& scrapedEpisodes = job->episodes();

            for (TvShowEpisode* episode : scrapedEpisodes) {
                // Map according to advanced settings
                const QStringList networks = helper::mapStudio(episode->networks(), mappings.studios);
                const Certification certification =
                    helper::mapCertification(episode->certification(), mappings.certifications);

                episode->setNetworks(networks);
                episode->setCertification(certification);
            }

            // Store in database
            TvShowPersistence database{*Manager::instance()->database()};
            const DatabaseId showsSettingsId = database.showsSettingsId(show);
            if (!database.replaceEpisodeList(showsSettingsId, scrapedEpisodes.values().toVector())) {
                box->showWarning(tr("Could not update some TV shows!"));
            }

            show->fillMissingEpisodes();
        });
    scrapeJob->start();
}
