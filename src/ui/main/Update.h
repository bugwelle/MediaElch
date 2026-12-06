#pragma once

namespace mediaelch {
class ApplicationUiConfiguration;
}

#include <QObject>

#include "settings/UpdateCheck.h"

class Update : public QObject
{
    Q_OBJECT

public:
    explicit Update(mediaelch::ApplicationUiConfiguration& config, QObject* parent = nullptr);

public slots:
    void checkForUpdate();

private slots:
    void onUpdateCheckFinished(mediaelch::UpdateCheck::Result result);

private:
    mediaelch::ApplicationUiConfiguration& m_config;
    mediaelch::UpdateCheck m_updateCheck;
};
