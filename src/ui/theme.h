#pragma once

#include <QColor>

class QApplication;

// Gruvbox dark (https://github.com/morhetz/gruvbox) for the Qt chrome around the editor.
// The editor area itself is painted with nvim's colors and is not affected.
namespace gruvbox {
inline const QColor bg0Hard{0x1d, 0x20, 0x21};
inline const QColor bg0{0x28, 0x28, 0x28};
inline const QColor bg1{0x3c, 0x38, 0x36};
inline const QColor bg2{0x50, 0x49, 0x45};
inline const QColor fg0{0xfb, 0xf1, 0xc7};
inline const QColor fg1{0xeb, 0xdb, 0xb2};
inline const QColor fg4{0xa8, 0x99, 0x84};
inline const QColor gray{0x92, 0x83, 0x74};
} // namespace gruvbox

// Fusion style + gruvbox palette + Iosevka for every widget except the editor,
// which uses its own font from settings.
void applyTheme(QApplication &app);
