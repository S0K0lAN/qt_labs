#pragma once

#include <QMainWindow>
#include <QImage>
#include <QTimer>
#include <array>

class ImageView;
class HistogramWidget;
class CurveEditor;
class QComboBox;
class QCheckBox;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onOpen();
    void onSave();
    void onSaveCurve();
    void onLoadCurve();
    void onCurveChanged();
    void onPresetTriggered();
    void onInterpModeChanged(int idx);
    void onRealtimeToggled(bool on);
    void applyLutNow();

private:
    void buildUi();
    void applyLutTo(const QImage &src, QImage &dst) const;

    // Применить LUT, обновить виды и гистограммы.
    void recomputeProcessed();

private:
    ImageView *m_srcView = nullptr;
    ImageView *m_dstView = nullptr;
    HistogramWidget *m_srcHist = nullptr;
    HistogramWidget *m_dstHist = nullptr;
    CurveEditor *m_curve = nullptr;
    QComboBox *m_interpCombo = nullptr;
    QCheckBox *m_realtimeCheck = nullptr;

    QImage m_src;
    QImage m_dst;

    // Дросселирующий таймер для реалтайма — чтобы при быстром драге
    // не перегружать вычислениями большие изображения.
    QTimer m_recomputeTimer;
    bool m_realtime = true;
};
