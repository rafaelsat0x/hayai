#pragma once

#include <QMainWindow>

class EditorWidget;
class QAction;
class FileTree;
class NvimClient;
class QFileSystemModel;
class Settings;

// Top bar above a splitter with the file tree on the left and nvim on the right.
// App-level key bindings come from `keymap.*`.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(const Settings &settings, const QString &rootDir, NvimClient *nvim);

protected:
    // Lets nvim decide: it quits (closing the app) or asks about unsaved changes.
    void closeEvent(QCloseEvent *event) override;

private:
    void openFile(const QString &path);
    // Creates a window-wide action for `keys`; the caller connects what it does.
    QAction *bind(const QString &keys);

    NvimClient *m_nvim;
    QFileSystemModel *m_model;
    FileTree *m_tree;
    EditorWidget *m_editor;
};
