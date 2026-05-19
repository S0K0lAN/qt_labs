#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QImage>
#include <QLabel>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QListWidget>
#include <QSpinBox>
#include "fourier.h"
#include "filters.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onLoadImage();
    void onSaveResult();
    void onComputeFFT();
    void onFilterTypeChanged(int);
    void onApplyFilter();
    void onAddNotch();
    void onRemoveNotch();

private:
    QImage m_original;       // original image
    QImage m_processed;      // last filtered image
    int m_H = 0;             // original H
    int m_W = 0;             // original W
    int m_Hp = 0;            // padded H
    int m_Wp = 0;            // padded W

    // Cached spectrum per channel (R,G,B), centered.
    std::vector<Fourier::ComplexMat> m_spectrum;
    bool m_haveSpectrum = false;

    // UI
    QLabel *m_lblOriginal;
    QLabel *m_lblSpectrum;
    QLabel *m_lblMask;
    QLabel *m_lblResult;
    QLabel *m_lblStatus;

    QComboBox *m_cbFilter;
    QDoubleSpinBox *m_sbR1;
    QDoubleSpinBox *m_sbR2;
    QLabel *m_lblR1;
    QLabel *m_lblR2;

    QListWidget *m_lstNotches;
    QDoubleSpinBox *m_sbNu;
    QDoubleSpinBox *m_sbNv;
    QDoubleSpinBox *m_sbNr;
    QPushButton *m_btnAddNotch;
    QPushButton *m_btnRemoveNotch;
    QLabel *m_lblNotch;

    QPushButton *m_btnLoad;
    QPushButton *m_btnSave;
    QPushButton *m_btnApply;

    Filters::FilterParams currentParams() const;
    void refreshMaskPreview();
    void setStatus(const QString &s);
};

#endif // MAINWINDOW_H
