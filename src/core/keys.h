#pragma once

#include <QString>

// Translates a Qt key press into Neovim key notation for nvim_input (`:help key-notation`),
// e.g. "a", "<CR>", "<C-w>", "<lt>". Returns an empty string for presses nvim doesn't
// need, such as a lone modifier key.
QString toNvimInput(int key, Qt::KeyboardModifiers modifiers, const QString &text);
