#pragma once

#include <QMainWindow>

#include <functional>

class EditorWidget;
class FileTree;
class NvimClient;
class QFileSystemModel;
class Settings;

// File tree on the left, nvim on the right, app-level key bindings from `keymap.*`.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(const Settings &settings, const QString &rootDir, NvimClient *nvim);

protected:
    // Lets nvim decide: it quits (closing the app) or asks about unsaved changes.
    void closeEvent(QCloseEvent *event) override;

private:
    void openFile(const QString &path);
    void bind(const QString &keys, const std::function<void()> &action);

    NvimClient *m_nvim;
    QFileSystemModel *m_model;
    FileTree *m_tree;
    EditorWidget *m_editor;
};
