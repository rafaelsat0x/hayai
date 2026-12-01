#include "ui/filetree.h"

#include <QKeyEvent>

void FileTree::keyPressEvent(QKeyEvent *event)
{
    if (event->modifiers() != Qt::NoModifier) {
        QTreeView::keyPressEvent(event);
        return;
    }

    int arrow = 0;
    switch (event->key()) {
    case Qt::Key_J: arrow = Qt::Key_Down; break;
    case Qt::Key_K: arrow = Qt::Key_Up; break;
    case Qt::Key_H: arrow = Qt::Key_Left; break;
    case Qt::Key_L:
        if (!model()->hasChildren(currentIndex())) {
            emit activated(currentIndex());
            return;
        }
        arrow = Qt::Key_Right;
        break;
    }
    if (!arrow) {
        QTreeView::keyPressEvent(event);
        return;
    }
    QKeyEvent translated(QEvent::KeyPress, arrow, Qt::NoModifier);
    QTreeView::keyPressEvent(&translated);
}
