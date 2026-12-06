#pragma once

#include "scrapers/movie/MovieScrapeJob.h"

#include <QString>
#include <QStringList>

namespace mediaelch {
namespace scraper {

class AebnApi;

class AebnScrapeJob : public MovieScrapeJob
{
    Q_OBJECT

public:
    AebnScrapeJob(AebnApi& api, Config _config, QString genre, bool downloadActorImages, QObject* parent = nullptr);
    ~AebnScrapeJob() override = default;
    void doStart() override;

private:
    void downloadActors(QStringList actorIds);
    void parseAndAssignInfos(const QString& html, QStringList& actorIds);
    void parseAndAssignActor(const QString& html, QString id);

private:
    AebnApi& m_api;
    QString m_genre;
    const bool m_downloadActorImages;
};

} // namespace scraper
} // namespace mediaelch
