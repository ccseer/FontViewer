#include "waterfalltab.h"

#include <QEvent>
#include <QFrame>
#include <QPainter>
#include <QPointer>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QtMath>

#include <algorithm>
#include <iterator>

#include "fontui.h"
#include "waterfallwidget.h"

namespace {
constexpr auto g_def_sample
    = "It is the time you have wasted for your rose that makes your "
      "rose so important.";

constexpr int kWaterfallSizes[] = {10, 12, 14, 16, 18, 24, 28, 36, 48, 72};
}  // namespace

WaterfallTab::WaterfallTab(QWidget *parent) : QWidget(parent)
{
    setFocusPolicy(Qt::NoFocus);

    auto *layout = new fontui::MinHfwGridLayout(this);
    layout->setContentsMargins(fontui::dp(8, m_dpr), fontui::dp(2, m_dpr),
                               fontui::dp(8, m_dpr), fontui::dp(8, m_dpr));
    layout->setSpacing(0);

    m_frame = new fontui::SurfaceFrame(this);
    m_scroll = new QScrollArea(m_frame);
    m_scroll->setObjectName(QStringLiteral("waterfall_scroll"));
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidgetResizable(true);
    m_scroll->verticalScrollBar()->setProperty("is_readonly", true);
    m_scroll->horizontalScrollBar()->setProperty("is_readonly", true);
    m_scroll->setFocusPolicy(Qt::NoFocus);
    m_scroll->installEventFilter(this);

    m_waterfall = new WaterfallWidget(m_scroll);
    m_waterfall->setFontProvider([this](int pt) {
        return m_font_provider ? m_font_provider(pt) : QFont();
    });
    m_waterfall->setSizes(
        QVector<int>(std::begin(kWaterfallSizes), std::end(kWaterfallSizes)));
    m_waterfall->setPreviewText(QString::fromUtf8(g_def_sample));
    m_scroll->setWidget(m_waterfall);
    m_frame->addContent(m_scroll);
    layout->addWidget(m_frame, 0, 0);

    connect(m_waterfall, &WaterfallWidget::sigSizeClicked, this, [this](int pt) {
        emit sigSizeClicked(pt);
        emit sigInteractionClearFocus();
    });
    connect(m_waterfall, &WaterfallWidget::sigZoomRequested, this,
            [this](int steps) {
                emit sigZoomRequested(steps);
                emit sigInteractionClearFocus();
            });
}

void WaterfallTab::setDpr(qreal dpr)
{
    const qreal clamped = fontui::clampDpr(dpr);
    if (qFuzzyCompare(m_dpr, clamped)) {
        return;
    }
    m_dpr = clamped;
    if (layout()) {
        layout()->setContentsMargins(fontui::dp(8, m_dpr),
                                     fontui::dp(2, m_dpr),
                                     fontui::dp(8, m_dpr),
                                     fontui::dp(8, m_dpr));
    }
    if (m_frame) {
        m_frame->setDpr(m_dpr);
    }
    if (m_waterfall) {
        m_waterfall->setDpr(m_dpr);
    }
}

void WaterfallTab::setFontProvider(FontProvider provider)
{
    m_font_provider = std::move(provider);
    if (m_waterfall) {
        m_waterfall->setFontProvider([this](int pt) {
            return m_font_provider ? m_font_provider(pt) : QFont();
        });
    }
}

void WaterfallTab::setPreviewText(const QString &text)
{
    if (!m_waterfall) {
        return;
    }
    QString sample = text.trimmed();
    const int newline = sample.indexOf(QLatin1Char('\n'));
    if (newline >= 0) {
        sample = sample.left(newline).trimmed();
    }
    if (sample.isEmpty()) {
        sample = QString::fromUtf8(g_def_sample);
    }
    m_waterfall->setPreviewText(sample);
}

void WaterfallTab::setCurrentSize(int pt)
{
    m_current_pt = pt;
    if (!m_waterfall) {
        return;
    }
    QVector<int> sizes(std::begin(kWaterfallSizes), std::end(kWaterfallSizes));
    if (pt > 0 && !sizes.contains(pt)) {
        sizes.append(pt);
    }
    std::sort(sizes.begin(), sizes.end());
    m_waterfall->setSizes(sizes);
    m_waterfall->setCurrentSize(pt);

    m_needs_scroll = true;
    ensureRowVisible(pt);
    if (m_needs_scroll) {
        ensureRowVisibleLater();
    }
}

void WaterfallTab::setInverted(bool on)
{
    if (m_waterfall) {
        m_waterfall->setInverted(on);
    }
    if (m_frame) {
        m_frame->setInverted(on);
    }
}

void WaterfallTab::refreshFont()
{
    if (m_waterfall) {
        m_waterfall->refreshFont();
    }
}

void WaterfallTab::refreshTheme()
{
    if (m_frame) {
        m_frame->update();
    }
    if (m_waterfall) {
        m_waterfall->update();
    }
}

QPixmap WaterfallTab::renderPixmap(qreal dpr) const
{
    if (!m_waterfall) {
        return {};
    }
    const QSize logical = m_waterfall->contentSize();
    QPixmap pix(
        QSize(qCeil(logical.width() * dpr), qCeil(logical.height() * dpr)));
    if (!pix.isNull()) {
        pix.setDevicePixelRatio(dpr);
        pix.fill(m_waterfall->baseColor());
        QPainter painter(&pix);
        m_waterfall->renderContent(&painter);
        painter.end();
    }
    return pix;
}

bool WaterfallTab::prepareSvgExport(
    QSize &size_out,
    QColor &background_out,
    std::function<void(QPainter &)> &draw_out) const
{
    if (!m_waterfall) {
        return false;
    }
    size_out       = m_waterfall->contentSize();
    background_out = m_waterfall->baseColor();
    QPointer<WaterfallWidget> safe_wf(m_waterfall);
    draw_out = [safe_wf](QPainter &p) {
        if (safe_wf) {
            safe_wf->renderContent(&p);
        }
    };
    return true;
}

void WaterfallTab::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange
        || event->type() == QEvent::ApplicationPaletteChange
        || event->type() == QEvent::StyleChange) {
        refreshTheme();
    }
}

bool WaterfallTab::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_scroll && event->type() == QEvent::Show) {
        if (m_needs_scroll) {
            ensureRowVisibleLater();
        }
        return false;
    }
    return QWidget::eventFilter(watched, event);
}

void WaterfallTab::ensureRowVisible(int pt)
{
    if (!m_scroll || !m_waterfall || !m_scroll->isVisible()) {
        return;
    }
    const QRectF row = m_waterfall->rowRect(pt);
    if (!row.isValid()) {
        return;
    }
    QScrollBar *bar  = m_scroll->verticalScrollBar();
    const int page_h = m_scroll->viewport()->height();
    if (page_h <= 0) {
        return;
    }
    m_needs_scroll = false;
    const int top    = int(row.top());
    const int bottom = int(row.bottom());
    const int pad    = fontui::dp(8, m_dpr);
    if (top < bar->value()) {
        bar->setValue(qMax(0, top - pad));
    }
    else if (bottom > bar->value() + page_h) {
        bar->setValue(bottom - page_h + pad);
    }
}

void WaterfallTab::ensureRowVisibleLater()
{
    if (m_ensure_pending) {
        return;
    }
    m_ensure_pending = true;
    // The row list can grow while a size is being applied (a custom size is
    // inserted on the fly). QScrollArea only refreshes its scroll bar range when
    // the child's posted LayoutRequest is processed, so a synchronous call here
    // would clamp against the previous range.
    QTimer::singleShot(0, this, [this]() {
        m_ensure_pending = false;
        ensureRowVisible(m_current_pt);
    });
}
