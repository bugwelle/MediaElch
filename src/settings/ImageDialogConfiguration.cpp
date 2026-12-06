#include "settings/ImageDialogConfiguration.h"
#include "media/NameFormatter.h"
#include "settings/Settings.h"

namespace {

constexpr char moduleName[] = "image_dialog";
const Settings::Key KEY_IMAGE_DIALOG_SIZE(moduleName, "ImageDialog/Size");
const Settings::Key KEY_IMAGE_DIALOG_POSITION(moduleName, "ImageDialog/Pos");

Settings::Key previewSizeKey(ImageType type)
{
    return {moduleName, QStringLiteral("ImageDialog/PreviewSize_%1").arg(static_cast<int>(type))};
}

} // namespace

ImageDialogConfiguration::ImageDialogConfiguration(Settings& settings) : m_settings{settings}
{
}

void ImageDialogConfiguration::init()
{
    m_settings.setDefaultValue(KEY_IMAGE_DIALOG_SIZE, QVariant{});
    m_settings.setDefaultValue(KEY_IMAGE_DIALOG_POSITION, QVariant{});
}

QSize ImageDialogConfiguration::dialogSize()
{
    return m_settings.value(KEY_IMAGE_DIALOG_SIZE).toSize();
}

void ImageDialogConfiguration::setDialogSize(QSize size)
{
    m_settings.setValue(KEY_IMAGE_DIALOG_SIZE, size);
}

QPoint ImageDialogConfiguration::dialogPosition()
{
    return m_settings.value(KEY_IMAGE_DIALOG_POSITION).toPoint();
}

void ImageDialogConfiguration::setDialogPosition(QPoint position)
{
    m_settings.setValue(KEY_IMAGE_DIALOG_POSITION, position);
}

int ImageDialogConfiguration::previewSize(ImageType type)
{
    const auto key = previewSizeKey(type);
    m_settings.setDefaultValue(key, 8);
    return m_settings.value(key).toInt();
}

void ImageDialogConfiguration::setPreviewSize(ImageType type, int size)
{
    const auto key = previewSizeKey(type);
    m_settings.setDefaultValue(key, 8);
    m_settings.setValue(key, size);
}

mediaelch::DirectoryPath ImageDialogConfiguration::lastImagePath()
{
    return m_settings.lastImagePath();
}

void ImageDialogConfiguration::setLastImagePath(mediaelch::DirectoryPath path)
{
    m_settings.setLastImagePath(path);
}

QString ImageDialogConfiguration::formatSearchText(QString text)
{
    text.replace(" - ", " ");
    text.replace("-", " ");
    return NameFormatter(m_settings.excludeWords()).formattedName(text);
}

bool ImageDialogConfiguration::dontShowDeleteImageConfirm() const
{
    return m_settings.dontShowDeleteImageConfirm();
}

void ImageDialogConfiguration::setDontShowDeleteImageConfirm(bool skip)
{
    m_settings.setDontShowDeleteImageConfirm(skip);
}
