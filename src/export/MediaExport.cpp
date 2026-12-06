#include "export/MediaExport.h"

#include "data/concert/Concert.h"
#include "data/movie/Movie.h"
#include "data/tv_show/TvShow.h"
#include "data/tv_show/TvShowEpisode.h"
#include "export/SimpleEngine.h"
#include "globals/Manager.h"
#include "log/Log.h"
#include "media/StreamDetails.h"

#include <QApplication>
#include <QEventLoop>

namespace mediaelch {

MediaExport::MediaExport(std::atomic_bool& cancelFlag, QStringList sortTokens, QObject* parent) :
    QObject(parent), m_canceled{cancelFlag}, m_sortTokens{std::move(sortTokens)}
{
}

void MediaExport::doExport(ExportTemplate& exportTemplate,
    QDir directory,
    const QVector<ExportTemplate::ExportSection>& sections)
{
    QDir::setCurrent(directory.path());

    switch (exportTemplate.templateEngine()) {
    case ExportEngine::Simple:
        SimpleEngine engine(exportTemplate, directory, m_canceled, m_sortTokens);
        connect(&engine, &SimpleEngine::sigItemExported, this, [&]() { emit sigItemExported(); });

        if (!m_canceled && sections.contains(ExportTemplate::ExportSection::Movies)) {
            engine.exportMovies(Manager::instance()->movieModel()->movies());
        }

        if (!m_canceled && sections.contains(ExportTemplate::ExportSection::TvShows)) {
            engine.exportTvShows(Manager::instance()->tvShowModel()->tvShows());
        }

        if (!m_canceled && sections.contains(ExportTemplate::ExportSection::Concerts)) {
            engine.exportConcerts(Manager::instance()->concertModel()->concerts());
        }
        return;
    }
    qCCritical(generic) << "[MediaExport] Unknown template engine!";
}

} // namespace mediaelch
