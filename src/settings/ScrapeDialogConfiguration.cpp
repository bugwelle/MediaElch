#include "settings/ScrapeDialogConfiguration.h"
#include "settings/MetadataConfiguration.h"
#include "settings/Settings.h"

namespace mediaelch {

bool ScrapeDialogConfiguration::showAdultScrapers() const
{
    return m_settings.showAdultScrapers();
}

bool ScrapeDialogConfiguration::downloadActorImages() const
{
    return m_settings.downloadActorImages();
}

bool ScrapeDialogConfiguration::multiScrapeSaveEach() const
{
    return m_settings.multiScrapeSaveEach();
}

bool ScrapeDialogConfiguration::multiScrapeOnlyWithId() const
{
    return m_settings.multiScrapeOnlyWithId();
}

int ScrapeDialogConfiguration::currentMovieScraper() const
{
    return m_settings.currentMovieScraper();
}

QString ScrapeDialogConfiguration::currentTvShowScraper() const
{
    return m_settings.currentTvShowScraper();
}

QString ScrapeDialogConfiguration::currentConcertScraper() const
{
    return m_settings.currentConcertScraper();
}

int ScrapeDialogConfiguration::tvShowUpdateOption() const
{
    return m_settings.tvShowUpdateOption();
}

SeasonOrder ScrapeDialogConfiguration::seasonOrder() const
{
    return m_settings.seasonOrder();
}

void ScrapeDialogConfiguration::setMultiScrapeSaveEach(bool value)
{
    m_settings.setMultiScrapeSaveEach(value);
}

void ScrapeDialogConfiguration::setMultiScrapeOnlyWithId(bool value)
{
    m_settings.setMultiScrapeOnlyWithId(value);
}

void ScrapeDialogConfiguration::setCurrentMovieScraper(int value)
{
    m_settings.setCurrentMovieScraper(value);
}

void ScrapeDialogConfiguration::setCurrentTvShowScraper(const QString& value)
{
    m_settings.setCurrentTvShowScraper(value);
}

void ScrapeDialogConfiguration::setCurrentConcertScraper(const QString& value)
{
    m_settings.setCurrentConcertScraper(value);
}

void ScrapeDialogConfiguration::setTvShowUpdateOption(int value)
{
    m_settings.setTvShowUpdateOption(value);
}

void ScrapeDialogConfiguration::setSeasonOrder(SeasonOrder value)
{
    m_settings.setSeasonOrder(value);
}

QSet<MovieScraperInfo> ScrapeDialogConfiguration::movieInfos(const QString& id) const
{
    return m_settings.scraperInfos<MovieScraperInfo>(id);
}

QSet<MusicScraperInfo> ScrapeDialogConfiguration::musicInfos(const QString& id) const
{
    return m_settings.scraperInfos<MusicScraperInfo>(id);
}

QSet<ConcertScraperInfo> ScrapeDialogConfiguration::scraperInfosConcert(const QString& id) const
{
    return m_settings.scraperInfosConcert(id);
}

QSet<ShowScraperInfo> ScrapeDialogConfiguration::scraperInfosShow(const QString& id) const
{
    return m_settings.scraperInfosShow(id);
}

QSet<EpisodeScraperInfo> ScrapeDialogConfiguration::scraperInfosEpisode(const QString& id) const
{
    return m_settings.scraperInfosEpisode(id);
}

void ScrapeDialogConfiguration::setScraperInfos(const QString& id, const QSet<MovieScraperInfo>& infos)
{
    m_settings.setScraperInfos(id, infos);
}

void ScrapeDialogConfiguration::setScraperInfos(const QString& id, const QSet<MusicScraperInfo>& infos)
{
    m_settings.setScraperInfos(id, infos);
}

void ScrapeDialogConfiguration::setScraperInfosConcert(const QString& id, const QSet<ConcertScraperInfo>& infos)
{
    m_settings.setScraperInfosConcert(id, infos);
}

void ScrapeDialogConfiguration::setScraperInfosShow(const QString& id, const QSet<ShowScraperInfo>& infos)
{
    m_settings.setScraperInfosShow(id, infos);
}

void ScrapeDialogConfiguration::setScraperInfosEpisode(const QString& id, const QSet<EpisodeScraperInfo>& infos)
{
    m_settings.setScraperInfosEpisode(id, infos);
}

void ScrapeDialogConfiguration::saveSettings()
{
    m_settings.saveSettings();
}

MetadataMappings ScrapeDialogConfiguration::metadataMappings() const
{
    return MetadataConfiguration(m_settings).mappings();
}

} // namespace mediaelch
