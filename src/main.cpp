#include "MainWindow.h"
#include <QApplication>
#include <QStyleFactory>

int main(int argc, char *argv[]) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    QApplication app(argc, argv);

    app.setApplicationName("Bing Wallpaper Setter");
    app.setApplicationDisplayName("Bing壁纸每日更新");
    app.setOrganizationName("BingWallpaper");
    app.setOrganizationDomain("bingwallpaper.local");

    // Fusion 更易于 QSS 统一控制视觉，跨平台表现一致
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setQuitOnLastWindowClosed(false);

    MainWindow window;
    //window.show();

    return app.exec();
}
