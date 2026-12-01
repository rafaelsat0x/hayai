#pragma once

#include <QTreeView>

// Tree view with vim motions: j/k move, h collapses or goes to the parent,
// l expands a folder or opens a file. Enter also opens (Qt's `activated`).
class FileTree : public QTreeView {
    Q_OBJECT

public:
    using QTreeView::QTreeView;

protected:
    void keyPressEvent(QKeyEvent *event) override;
};
