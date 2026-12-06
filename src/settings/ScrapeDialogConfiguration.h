#pragma once
#include "data/MetadataMappings.h"

#include "data/tv_show/SeasonOrder.h"
#include "scrapers/ScraperInfos.h"
#include "utils/Meta.h"
#include <QSet>
#include <QString>

class Settings;

namespace mediaelch {

class ScrapeDialogConfiguration
{
public:
    explicit ScrapeDialogConfiguration(Settings& settings) : m_settings{settings} {}

    ELCH_NODISCARD bool showAdultScrapers() const;
    ELCH_NODISCARD MetadataMappings metadataMappings() const;
    ELCH_NODISCARD bool downloadActorImages() const;
    ELCH_NODISCARD bool multiScrapeSaveEach() const;
    ELCH_NODISCARD bool multiScrapeOnlyWithId() const;
    ELCH_NODISCARD int currentMovieScraper() const;
    ELCH_NODISCARD QString currentTvShowScraper() const;
    ELCH_NODISCARD QString currentConcertScraper() const;
    ELCH_NODISCARD int tvShowUpdateOption() const;
    ELCH_NODISCARD SeasonOrder seasonOrder() const;
    void setMultiScrapeSaveEach(bool value);
    void setMultiScrapeOnlyWithId(bool value);
    void setCurrentMovieScraper(int value);
    void setCurrentTvShowScraper(const QString& value);
    void setCurrentConcertScraper(const QString& value);
    void setTvShowUpdateOption(int value);
    void setSeasonOrder(SeasonOrder value);
    ELCH_NODISCARD QSet<MovieScraperInfo> movieInfos(const QString& id) const;
    ELCH_NODISCARD QSet<MusicScraperInfo> musicInfos(const QString& id) const;
    ELCH_NODISCARD QSet<ConcertScraperInfo> scraperInfosConcert(const QString& id) const;
    ELCH_NODISCARD QSet<ShowScraperInfo> scraperInfosShow(const QString& id) const;
    ELCH_NODISCARD QSet<EpisodeScraperInfo> scraperInfosEpisode(const QString& id) const;
    void setScraperInfos(const QString& id, const QSet<MovieScraperInfo>& infos);
    void setScraperInfos(const QString& id, const QSet<MusicScraperInfo>& infos);
    void setScraperInfosConcert(const QString& id, const QSet<ConcertScraperInfo>& infos);
    void setScraperInfosShow(const QString& id, const QSet<ShowScraperInfo>& infos);
    void setScraperInfosEpisode(const QString& id, const QSet<EpisodeScraperInfo>& infos);
    void saveSettings();

private:
    Settings& m_settings;
};

} // namespace mediaelch
