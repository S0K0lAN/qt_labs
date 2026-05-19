#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QImage>
#include <QLabel>
#include <QScrollArea>
#include <QTableWidget>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <vector>

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onOpen();
    void onSave();
    void onReset();
    void onApplyLinear();
    void onApplyMedian();
    void onFillGauss();
    void onKernelSizeChanged();

private:
    void displayImage(const QImage &img);
    std::vector<std::vector<double>> readKernel() const;
    void writeKernel(const std::vector<std::vector<double>> &k);
    void rebuildKernelTable(int rows, int cols);

    QImage m_original;
    QImage m_current;

    QLabel *m_imageLabel;
    QScrollArea *m_scroll;
    QTableWidget *m_kernelTable;
    QSpinBox *m_rowsSpin;
    QSpinBox *m_colsSpin;
    QSpinBox *m_medianSpin;
    QSpinBox *m_gaussSizeSpin;
    QDoubleSpinBox *m_gaussSigmaSpin;
};

#endif // MAINWINDOW_H
