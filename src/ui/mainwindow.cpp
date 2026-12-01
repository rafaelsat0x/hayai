#include "ui/mainwindow.h"

#include "core/nvimclient.h"
#include "core/settings.h"
#include "ui/editorwidget.h"
#include "ui/filetree.h"

#include <QAction>
#include <QCloseEvent>
#include <QDir>
#include <QFileSystemModel>
#include <QSplitter>

MainWindow::MainWindow(const Settings &settings, const QString &rootDir, NvimClient *nvim)
    : m_nvim(nvim)
{
    setWindowTitle(QStringLiteral("%1 — Hayai").arg(QDir(rootDir).dirName()));
    resize(1200, 800);

    m_model = new QFileSystemModel(this);
    QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot;
    if (settings.value(QStringLiteral("fileTree.showHidden")).toBool())
        filters |= QDir::Hidden;
    m_model->setFilter(filters);
    m_model->setRootPath(rootDir);

    m_tree = new FileTree;
    m_tree->setModel(m_model);
    m_tree->setRootIndex(m_model->index(rootDir));
    m_tree->setHeaderHidden(true);
    for (int column = 1; column < m_model->columnCount(); ++column)
        m_tree->hideColumn(column); // size, type, date
    connect(m_tree, &QTreeView::activated, this, [this](const QModelIndex &index) {
        if (!m_model->isDir(index))
            openFile(m_model->filePath(index));
    });

    const QFont font(settings.value(QStringLiteral("editor.fontFamily")).toString(),
                     settings.value(QStringLiteral("editor.fontSize")).toInt());
    m_editor = new EditorWidget(nvim, font);

    auto *splitter = new QSplitter;
    splitter->addWidget(m_tree);
    splitter->addWidget(m_editor);
    splitter->setStretchFactor(1, 1);
    const int treeWidth = settings.value(QStringLiteral("fileTree.width")).toInt();
    splitter->setSizes({treeWidth, width() - treeWidth});
    setCentralWidget(splitter);

    bind(settings.value(QStringLiteral("keymap.focusTree")).toString(), [this] {
        m_tree->show();
        m_tree->setFocus();
    });
    bind(settings.value(QStringLiteral("keymap.focusEditor")).toString(), [this] {
        m_editor->setFocus();
    });
    bind(settings.value(QStringLiteral("keymap.toggleTree")).toString(), [this] {
        m_tree->setVisible(!m_tree->isVisible());
        if (!m_tree->isVisible())
            m_editor->setFocus();
    });

    m_editor->setFocus();
}

void MainWindow::bind(const QString &keys, const std::function<void()> &action)
{
    auto *shortcut = new QAction(this);
    shortcut->setShortcut(QKeySequence(keys));
    connect(shortcut, &QAction::triggered, this, action);
    addAction(shortcut);
}

void MainWindow::openFile(const QString &path)
{
    // nvim_cmd takes args unparsed, so paths need no escaping.
    const QVariantMap cmd{{QStringLiteral("cmd"), QStringLiteral("edit")},
                          {QStringLiteral("args"), QVariantList{path}}};
    m_nvim->request(QStringLiteral("nvim_cmd"), {cmd, QVariantMap{}});
    m_editor->setFocus();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!m_nvim->isRunning()) {
        event->accept();
        return;
    }
    event->ignore();
    m_nvim->notify(QStringLiteral("nvim_input"), {QStringLiteral("<C-\\><C-n>:confirm qa<CR>")});
    m_editor->setFocus();
}
