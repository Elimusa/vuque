#include "AppStorage.h"
#include "MainWindow.h"

#include <QApplication>
#include <QCoreApplication>

int main(int argc, char *argv[])
{
    QCoreApplication::setApplicationName(QStringLiteral("vuque"));
    QCoreApplication::setOrganizationName(QString());
    QApplication app(argc, argv);
    AppStorage::ensureDirectories();

    MainWindow window;
    window.show();

    return app.exec();
}
