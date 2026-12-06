#pragma once

namespace mediaelch {
class ApplicationUiConfiguration;
}

#include <QDialog>

namespace Ui {
class SupportDialog;
}

/**
 * \brief The SupportDialog class
 */
class SupportDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SupportDialog(mediaelch::ApplicationUiConfiguration& config, QWidget* parent = nullptr);
    ~SupportDialog() override;

private slots:
    void onAlreadyDonated();

private:
    mediaelch::ApplicationUiConfiguration& m_config;
    Ui::SupportDialog* ui;
};
