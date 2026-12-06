#pragma once

namespace mediaelch {
class ScrapeDialogConfiguration;
}

namespace mediaelch {
class MediaEditorConfiguration;
}

class ImageDialogConfiguration;

#include "data/concert/Concert.h"

#include <QContextMenuEvent>
#include <QLabel>
#include <QMenu>
#include <QPointer>
#include <QResizeEvent>
#include <QTableWidgetItem>
#include <QWidget>

namespace Ui {
class ConcertWidget;
}

class ClosableImage;

/**
 * \brief The ConcertWidget class
 */
class ConcertWidget : public QWidget
{
    Q_OBJECT

public:
    void setScrapeConfiguration(mediaelch::ScrapeDialogConfiguration& config) { m_scrapeConfiguration = &config; }
    void setEditorConfiguration(mediaelch::MediaEditorConfiguration& config) { m_editorConfiguration = &config; }
    void setImageConfiguration(ImageDialogConfiguration& config) { m_imageConfiguration = &config; }
    explicit ConcertWidget(QWidget* parent = nullptr);
    ~ConcertWidget() override;

public slots:
    void clear();
    void setConcert(Concert* concert);
    void onStartScraperSearch();
    void onSaveInformation();
    void onSaveAll();
    void onPlayConcert();
    void setEnabledTrue(Concert* concert = nullptr);
    void setDisabledTrue();
    void setBigWindow(bool bigWindow);
    /// \brief Updates the contents of the widget with the current concert infos.
    void updateConcertInfo();

protected:
    void resizeEvent(QResizeEvent* event) override;

signals:
    void setActionSearchEnabled(bool, MainWidgets);
    void setActionSaveEnabled(bool, MainWidgets);

private slots:
    void onInfoChanged();

    void onInfoLoadDone(Concert* concert);
    void onLoadDone(Concert* concert);
    void onLoadImagesStarted(Concert* concert);
    void onLoadingImages(Concert* concert, QSet<ImageType> imageTypes);
    void onDownloadProgress(Concert* concert, int current, int maximum);
    void onSetImage(Concert* concert, ImageType type, QByteArray imageData);

    void onChooseImage();
    void onDeleteImage();
    void onImageDropped(ImageType imageType, QUrl imageUrl);

    void concertNameChanged(QString text);
    void addGenre(QString genre);
    void removeGenre(QString genre);
    void addTag(QString tag);
    void removeTag(QString tag);
    void onRevertChanges();
    void onArtPageOne();
    void onArtPageTwo();

    void onRemoveExtraFanart(QString file);
    void onRemoveExtraFanart(QByteArray image);
    void onAddExtraFanart();
    void onExtraFanartDropped(QVector<QUrl> imageUrl);

    void updateImage(ImageType imageType, ClosableImage* image);

private:
    mediaelch::ScrapeDialogConfiguration* m_scrapeConfiguration{nullptr};
    mediaelch::MediaEditorConfiguration* m_editorConfiguration{nullptr};
    ImageDialogConfiguration* m_imageConfiguration{nullptr};
    Ui::ConcertWidget* ui;
    QPointer<Concert> m_concert = nullptr;
    QMovie* m_loadingMovie;
    QLabel* m_savingWidget;
    void updateImages(QSet<ImageType> images);
};
