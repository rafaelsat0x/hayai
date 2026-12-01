#include "ui/topbar.h"

#include "ui/theme.h"

#include <QAction>
#include <QHBoxLayout>
#include <QLabel>
#include <QTime>
#include <QTimer>
#include <QToolButton>

TopBar::TopBar(QAction *toggleTree, QWidget *parent)
    : QWidget(parent)
{
    setFixedHeight(20);
    setAutoFillBackground(true);

    auto *treeButton = new QToolButton;
    treeButton->setDefaultAction(toggleTree);
    treeButton->setAutoRaise(true);
    treeButton->setFocusPolicy(Qt::NoFocus); // clicking must not pull focus out of the editor
    treeButton->setFixedHeight(height());
    // Flat glyph: bright while the tree is shown, dim while hidden.
    treeButton->setStyleSheet(QStringLiteral("QToolButton { border: none; padding: 0 4px; color: %1; background: transparent; }"
                                             "QToolButton:checked { color: %2; background: transparent; }"
                                             "QToolButton:hover { background: %3; }")
                                  .arg(gruvbox::gray.name(), gruvbox::fg1.name(), gruvbox::bg1.name()));

    m_clock = new QLabel;
    QPalette clockPalette = m_clock->palette();
    clockPalette.setColor(QPalette::WindowText, gruvbox::fg4);
    m_clock->setPalette(clockPalette);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(4, 0, 8, 0);
    layout->addWidget(treeButton);
    layout->addStretch();
    layout->addWidget(m_clock);

    // Ticking every second keeps the minute change on time without timer math.
    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &TopBar::updateClock);
    timer->start(1000);
    updateClock();
}

void TopBar::updateClock()
{
    m_clock->setText(QTime::currentTime().toString(QStringLiteral("HH:mm")));
}
