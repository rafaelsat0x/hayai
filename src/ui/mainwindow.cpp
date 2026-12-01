#include "ui/mainwindow.h"

#include "core/nvimclient.h"
#include "core/settings.h"
#include "ui/editorwidget.h"
#include "ui/filetree.h"
#include "ui/topbar.h"

#include <QAction>
#include <QCloseEvent>
#include <QDir>
#include <QFileSystemModel>
#include <QSplitter>
#include <QVBoxLayout>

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
    m_tree->setFrameShape(QFrame::NoFrame);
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
    splitter->setHandleWidth(1);
    const int treeWidth = settings.value(QStringLiteral("fileTree.width")).toInt();
    splitter->setSizes({treeWidth, width() - treeWidth});

    // Checkable, so the top bar button and the shortcut share one on/off state.
    QAction *toggleTree = bind(settings.value(QStringLiteral("keymap.toggleTree")).toString());
    toggleTree->setCheckable(true);
    toggleTree->setChecked(true);
    toggleTree->setText(QStringLiteral("\u25E7")); // ◧, a sidebar-like glyph in Iosevka
    toggleTree->setToolTip(QStringLiteral("Toggle file tree (%1)")
                               .arg(toggleTree->shortcut().toString(QKeySequence::NativeText)));
    connect(toggleTree, &QAction::toggled, this, [this](bool visible) {
        m_tree->setVisible(visible);
        if (!visible)
            m_editor->setFocus();
    });
    connect(bind(settings.value(QStringLiteral("keymap.focusTree")).toString()), &QAction::triggered, this,
            [this, toggleTree] {
                toggleTree->setChecked(true);
                m_tree->setFocus();
            });
    connect(bind(settings.value(QStringLiteral("keymap.focusEditor")).toString()), &QAction::triggered,
            this, [this] { m_editor->setFocus(); });

    auto *central = new QWidget;
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(new TopBar(toggleTree));
    layout->addWidget(splitter);
    setCentralWidget(central);

    m_editor->setFocus();
}

QAction *MainWindow::bind(const QString &keys)
{
    auto *action = new QAction(this);
    action->setShortcut(QKeySequence(keys));
    addAction(action);
    return action;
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
