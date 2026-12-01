#include "core/nvimclient.h"
#include "core/settings.h"
#include "ui/mainwindow.h"
#include "ui/theme.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QStandardPaths>

// Usage: hayai [folder-or-file]
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Hayai"));
    applyTheme(app);

    const QString settingsPath = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QStringLiteral("/hayai/settings.json");
    const Settings settings = Settings::load(settingsPath);
    if (!settings.warnings().isEmpty())
        QMessageBox::warning(nullptr, QStringLiteral("Hayai settings"), settings.warnings().join(QLatin1Char('\n')));

    // A folder becomes the tree root. A file opens in nvim, with its folder as the root.
    QString rootDir = QDir::currentPath();
    QStringList nvimArgs;
    if (const QStringList args = QApplication::arguments(); args.size() > 1) {
        const QFileInfo target(args.at(1));
        if (target.isDir()) {
            rootDir = target.absoluteFilePath();
        } else {
            rootDir = target.absolutePath();
            nvimArgs << target.absoluteFilePath();
        }
    }

    NvimClient nvim;
    const QString nvimPath = settings.value(QStringLiteral("nvim.path")).toString();
    if (!nvim.start(nvimPath, nvimArgs, rootDir)) {
        QMessageBox::critical(nullptr, QStringLiteral("Hayai"),
                              QStringLiteral("Could not start Neovim (\"%1\"). Set \"nvim.path\" in %2.")
                                  .arg(nvimPath, settingsPath));
        return 1;
    }
    QObject::connect(&nvim, &NvimClient::exited, &app, &QApplication::quit);

    MainWindow window(settings, rootDir, &nvim);
    window.show();
    return app.exec();
}
