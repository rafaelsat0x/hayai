#include "ui/theme.h"

#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QStyleFactory>

void applyTheme(QApplication &app)
{
    // Fusion honors the palette everywhere; the platform style may ignore it.
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    using namespace gruvbox;
    QPalette palette;
    palette.setColor(QPalette::Window, bg0Hard);
    palette.setColor(QPalette::WindowText, fg1);
    palette.setColor(QPalette::Base, bg0Hard);
    palette.setColor(QPalette::Text, fg1);
    palette.setColor(QPalette::Button, bg0Hard);
    palette.setColor(QPalette::ButtonText, fg1);
    palette.setColor(QPalette::ToolTipBase, bg0);
    palette.setColor(QPalette::ToolTipText, fg1);
    palette.setColor(QPalette::HighlightedText, fg0);
    palette.setColor(QPalette::Active, QPalette::Highlight, bg2);
    palette.setColor(QPalette::Inactive, QPalette::Highlight, bg1); // window not focused
    app.setPalette(palette);

    QFont font = QApplication::font();
    font.setFamily(QStringLiteral("Iosevka"));
    app.setFont(font);
}
