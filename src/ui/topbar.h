#pragma once

#include <QWidget>

class QAction;
class QLabel;

// Thin bar above the tree and editor: file tree toggle on the left, 24h clock on the right.
class TopBar : public QWidget {
    Q_OBJECT

public:
    // `toggleTree` is the window's checkable action, so the button and the
    // keyboard shortcut always agree on whether the tree is shown.
    explicit TopBar(QAction *toggleTree, QWidget *parent = nullptr);

private:
    void updateClock();

    QLabel *m_clock;
};
