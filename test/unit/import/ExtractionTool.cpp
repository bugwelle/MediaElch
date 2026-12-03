#include <QCoreApplication>
#include <QFileInfo>
#include <QTimer>
#include <cstdio>

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    const QString mode = QFileInfo(app.arguments().last()).baseName();

    if (mode == "failure") {
        return 7;
    }
    if (mode == "stderr") {
        std::fputs("Synthetic extraction failure\n", stderr);
        std::fflush(stderr);
        return 2;
    }

    std::fputs("Extracting 42%\n", stdout);
    std::fflush(stdout);
    if (mode == "cancel") {
        QTimer::singleShot(30000, &app, &QCoreApplication::quit);
        return app.exec();
    }
    return 0;
}
