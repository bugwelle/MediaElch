#pragma once

namespace mediaelch {
class LibraryUiConfiguration;
}

#include <QMap>
#include <QModelIndex>
#include <QVector>
#include <QWidget>

namespace Ui {
class MovieDuplicates;
}

class Movie;
class MovieProxyModel;
class QMenu;

class MovieDuplicates : public QWidget
{
    Q_OBJECT

public:
    void setLibraryConfiguration(mediaelch::LibraryUiConfiguration& config);
    explicit MovieDuplicates(QWidget* parent = nullptr);
    ~MovieDuplicates() override;

signals:
    void sigJumpToMovie(Movie*);

private slots:
    void detectDuplicates();
    void onItemActivated(QModelIndex /*index*/, QModelIndex /*previous*/);

    void showContextMenu(QPoint point);
    void onOpenDetailPage();
    void onOpenFolder();
    void onOpenNfo();
    void onJumpToMovie(const QModelIndex& index);

private:
    mediaelch::LibraryUiConfiguration* m_libraryConfiguration{nullptr};
    void createContextMenu();
    Movie* activeMovie();

    Ui::MovieDuplicates* ui;
    MovieProxyModel* m_movieProxyModel;
    QMenu* m_contextMenu = nullptr;

    QMap<Movie*, QVector<Movie*>> m_duplicateMovies;
};
