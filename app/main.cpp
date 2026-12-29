#include <cstdlib>

#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char* argv[])
{
    QGuiApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("ForgePilot"));
    QCoreApplication::setApplicationName(QStringLiteral("ForgePilot"));

    QQmlApplicationEngine engine;
    engine.loadFromModule("ForgePilot.App", "Main");

    if (engine.rootObjects().isEmpty()) {
        return EXIT_FAILURE;
    }

    return application.exec();
}
