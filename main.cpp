#include "mainwindow.h"

#include <QApplication>
#include <QDir>
#include <QIcon>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("文本编辑器");
    QApplication::setApplicationDisplayName("文本编辑器");

    // Linux 下部分精简桌面没有配置图标主题，这里补一次搜索路径；
    // Windows / macOS 上 fromTheme 为空时会回退到 QStyle 标准图标，不影响功能
    if (QIcon::fromTheme("edit-cut").isNull() && QDir("/usr/share/icons").exists()) {
        QStringList paths = QIcon::themeSearchPaths();
        if (!paths.contains("/usr/share/icons"))
            paths << "/usr/share/icons";
        QIcon::setThemeSearchPaths(paths);
        QIcon::setThemeName("Humanity");
    }

    MainWindow window;
    window.show();

    // 支持“用编辑器打开文件”：TextEditor 文件路径
    if (app.arguments().size() > 1) {
        QString error;
        if (!window.loadFile(app.arguments().at(1), &error)) {
            QMessageBox::warning(&window, "打开失败", error);
        }
    }

    return app.exec();
}
