#pragma once

namespace mediaelch {
class ApplicationUiConfiguration;
}

#include <QDialog>

namespace Ui {
class AboutDialog;
} // namespace Ui

class AboutDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AboutDialog(mediaelch::ApplicationUiConfiguration& config, QWidget* parent = nullptr);
    ~AboutDialog() override;

private slots:
    void copyToClipboard();

private:
    mediaelch::ApplicationUiConfiguration& m_config;
    void setDeveloperDetails();
    void setLibraryDetails();
    Ui::AboutDialog* ui;
};
