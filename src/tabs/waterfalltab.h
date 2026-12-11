#pragma once

#include <QColor>
#include <QFont>
#include <QPixmap>
#include <QSize>
#include <QString>
#include <QVector>
#include <QWidget>

#include <functional>

namespace fontui {
class SurfaceFrame;
}

class QPainter;
class QScrollArea;
class WaterfallWidget;

class WaterfallTab : public QWidget {
    Q_OBJECT

public:
    using FontProvider = std::function<QFont(int)>;

    explicit WaterfallTab(QWidget *parent = nullptr);

    void setDpr(qreal dpr);
    void setFontProvider(FontProvider provider);
    void setPreviewText(const QString &text);
    void setCurrentSize(int pt);
    void setInverted(bool on);
    void refreshFont();
    void refreshTheme();

    QPixmap renderPixmap(qreal dpr) const;
    bool prepareSvgExport(QSize &size_out,
                          QColor &background_out,
                          std::function<void(QPainter &)> &draw_out) const;

    Q_SIGNAL void sigSizeClicked(int pt);
    Q_SIGNAL void sigZoomRequested(int steps);
    Q_SIGNAL void sigInteractionClearFocus();

protected:
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void ensureRowVisible(int pt);
    void ensureRowVisibleLater();

    FontProvider m_font_provider;
    int m_current_pt       = 16;
    qreal m_dpr            = 1.0;
    bool m_ensure_pending  = false;
    bool m_needs_scroll    = false;

    fontui::SurfaceFrame *m_frame    = nullptr;
    QScrollArea *m_scroll            = nullptr;
    WaterfallWidget *m_waterfall     = nullptr;
};
