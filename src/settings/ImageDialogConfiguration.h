#pragma once

#include "globals/Globals.h"
#include "media/Path.h"
#include <QPoint>
#include <QSize>

class Settings;

class ImageDialogConfiguration
{
public:
    explicit ImageDialogConfiguration(Settings& settings);

    void init();
    ELCH_NODISCARD bool dontShowDeleteImageConfirm() const;
    void setDontShowDeleteImageConfirm(bool skip);

    ELCH_NODISCARD QSize dialogSize();
    void setDialogSize(QSize size);

    ELCH_NODISCARD QPoint dialogPosition();
    void setDialogPosition(QPoint position);

    ELCH_NODISCARD int previewSize(ImageType type);
    void setPreviewSize(ImageType type, int size);

    ELCH_NODISCARD mediaelch::DirectoryPath lastImagePath();
    void setLastImagePath(mediaelch::DirectoryPath path);
    ELCH_NODISCARD QString formatSearchText(QString text);

private:
    Settings& m_settings;
};
