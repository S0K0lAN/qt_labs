#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QImage>

class QLabel;
class QComboBox;
class QSpinBox;
class QDoubleSpinBox;
class QPushButton;
class QScrollArea;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onOpen();
    void onSave();
    void onApply();
    void onMethodChanged(int idx);

private:
    void updateView();
    void updateParamVisibility();

    QImage m_original;   // grayscale source
    QImage m_result;     // binarized

    QLabel *m_originalLabel{nullptr};
    QLabel *m_resultLabel{nullptr};
    QScrollArea *m_origScroll{nullptr};
    QScrollArea *m_resScroll{nullptr};

    QComboBox *m_methodBox{nullptr};
    QSpinBox  *m_windowSpin{nullptr};
    QDoubleSpinBox *m_kSpin{nullptr};
    QDoubleSpinBox *m_rSpin{nullptr};
    QDoubleSpinBox *m_aSpin{nullptr};
    QLabel *m_windowLabel{nullptr};
    QLabel *m_kLabel{nullptr};
    QLabel *m_rLabel{nullptr};
    QLabel *m_aLabel{nullptr};

    QPushButton *m_applyBtn{nullptr};
    QPushButton *m_openBtn{nullptr};
    QPushButton *m_saveBtn{nullptr};
};

#endif // MAINWINDOW_H
