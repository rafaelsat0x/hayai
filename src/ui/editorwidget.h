#pragma once

#include "core/screen.h"

#include <QFont>
#include <QWidget>

class NvimClient;

// Paints nvim's grid and sends keyboard input to nvim. Attaches as nvim's UI on the
// first resize, when the widget's size (and so the grid size) is known.
class EditorWidget : public QWidget {
    Q_OBJECT

public:
    EditorWidget(NvimClient *nvim, const QFont &font, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void inputMethodEvent(QInputMethodEvent *event) override;
    bool focusNextPrevChild(bool next) override;

private:
    void onNotification(const QString &method, const QVariantList &params);
    void paintCursor(QPainter &painter) const;

    NvimClient *m_nvim;
    Screen m_screen;
    QFont m_font;
    int m_cellWidth = 1;
    int m_cellHeight = 1;
    qreal m_ascent = 0;
    bool m_attached = false;
};
