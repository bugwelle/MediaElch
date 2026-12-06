#include "scrapers/movie/custom/CustomMovieScraperConfiguration.h"

#include "scrapers/movie/custom/CustomMovieScraper.h"

namespace mediaelch {
namespace scraper {


CustomMovieScraperConfiguration::CustomMovieScraperConfiguration(Settings& settings, QObject* parent) :
    QObject(parent), ScraperConfiguration(QString(CustomMovieScraper::ID), settings)
{
    connect(&settings, &Settings::sigSettingsSaved, this, &CustomMovieScraperConfiguration::detailScraperMapChanged);
}

void CustomMovieScraperConfiguration::init()
{
    // FIXME
}

Locale CustomMovieScraperConfiguration::language()
{
    return Locale::NoLocale;
}

void CustomMovieScraperConfiguration::setLanguage(const Locale& value)
{
    Q_UNUSED(value)
    // no-op
}

QMap<MovieScraperInfo, QString> CustomMovieScraperConfiguration::detailScraperMap() const
{
    return settings().customMovieScraper();
}

void CustomMovieScraperConfiguration::setDetailScraperMap(QMap<MovieScraperInfo, QString> customMovieScraper)
{
    settings().setCustomMovieScraper(std::move(customMovieScraper));
    emit detailScraperMapChanged();
}

bool CustomMovieScraperConfiguration::usePlotForOutline() const
{
    return settings().usePlotForOutline();
}

bool CustomMovieScraperConfiguration::ignoreDuplicateOriginalTitle() const
{
    return settings().ignoreDuplicateOriginalTitle();
}

} // namespace scraper
} // namespace mediaelch
