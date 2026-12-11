#pragma once

#include <QByteArray>
#include <QColor>
#include <QFont>
#include <QHash>
#include <QPixmap>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QVector>
#include <QWidget>

#include <functional>

#include "engine/fontinspectorengine.h"

class FontPreviewEdit;
class OpenTypeFeaturesBar;
class QComboBox;
class QFrame;
class QLabel;
class QPainter;
class QPushButton;
class QSettings;
class QSlider;

class TextPreviewTab : public QWidget {
    Q_OBJECT

public:
    struct CustomPreset {
        QString title;
        QString content;
    };

    explicit TextPreviewTab(QWidget *parent = nullptr);

    void setDpr(qreal dpr);
    void loadPresets(QSettings &ini);
    void setCustomPresets(const QVector<CustomPreset> &presets);
    void applyFont(const QFont &text_font);
    void clearUndoHistory();
    void closeAaPanel();

    void setCurrentText(const QString &t);
    QString currentText() const;
    QString lastEditedText() const
    {
        return m_last_edited;
    }

    void setLineHeight(qreal h);
    qreal lineHeight() const
    {
        return m_line_height;
    }

    void setLetterSpacing(qreal s);
    qreal letterSpacing() const
    {
        return m_letter_spacing;
    }

    void setInvertPreview(bool on);
    bool isInvertPreview() const
    {
        return m_invert_preview;
    }

    void applyInvertPreview();
    void updateShortcutTooltips(const QString &invert_hint,
                                const QString &reset_ot_hint = {});

    void setOpenTypeFeatures(const QVector<FontFeatureInfo> &features);
    void setFeatureEnabled(const QByteArray &tag, bool enabled);
    bool isFeatureEnabled(const QByteArray &tag) const;
    void resetOpenTypeFeatures();
    bool hasOpenTypeOverrides() const;
    const QHash<QByteArray, bool> &openTypeOverrides() const;
    QVector<QPushButton *> featurePillButtons() const;
    OpenTypeFeaturesBar *featuresBar() const
    {
        return m_features_bar;
    }

    QPixmap renderPixmap(qreal dpr) const;
    bool prepareSvgExport(QSize &size_out,
                          QColor &background_out,
                          std::function<void(QPainter &)> &draw_out) const;

    Q_SIGNAL void sigToast(const QString &msg);
    Q_SIGNAL void sigPreviewTextChanged(const QString &text);
    Q_SIGNAL void sigZoomRequested(int steps);
    Q_SIGNAL void sigLetterSpacingChanged(qreal s);
    Q_SIGNAL void sigFeaturesChanged();
    Q_SIGNAL void sigInteractionClearFocus();
    Q_SIGNAL void sigInvertPreviewChanged(bool on);

protected:
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void onPresetChanged(int index);
    void ensureRecentItem();
    void onUserEdited();
    void repositionAaPanel();

    QSizeF prepareEditDocumentSize() const;
    void drawEditDocument(QPainter &painter, const QSizeF &doc_size) const;
    void updateLayoutMetrics();
    void refreshToolbarAndAaPanel();
    void syncFeaturesDrawerState();
    bool hasCustomState() const;
    void updateResetButtonState();
    void resetPreviewSettings();

    qreal m_dpr = 1.0;

    FontPreviewEdit *m_edit             = nullptr;
    QWidget *m_surface_frame            = nullptr;
    QWidget *m_surface_host             = nullptr;
    QComboBox *m_combo_preset           = nullptr;
    QWidget *m_line_host                = nullptr;
    QSlider *m_slider_line              = nullptr;
    QSlider *m_slider_space             = nullptr;
    QLabel *m_label_line                = nullptr;
    QLabel *m_label_space               = nullptr;
    QPushButton *m_btn_invert           = nullptr;
    QPushButton *m_btn_aa               = nullptr;
    QPushButton *m_btn_features         = nullptr;
    QPushButton *m_btn_reset            = nullptr;
    QFrame *m_aa_panel                  = nullptr;
    QWidget *m_toolbar                  = nullptr;
    OpenTypeFeaturesBar *m_features_bar = nullptr;

    bool m_invert_preview    = false;
    bool m_features_expanded = false;
    bool m_recent_present    = false;
    qreal m_line_height      = 1.4;
    qreal m_letter_spacing   = 0.0;
    QString m_last_edited;
    QString m_invert_hint;
    QString m_reset_ot_hint;
};
