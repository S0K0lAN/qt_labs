#include "mainwindow.h"
#include "binarization.h"

#include <QLabel>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QScrollArea>
#include <QPixmap>
#include <QImageReader>
#include <QElapsedTimer>
#include <QStatusBar>
#include <QGroupBox>

enum MethodIndex {
    M_Gavrilov = 0,
    M_Otsu,
    M_Niblack,
    M_Sauvola,
    M_Wolf,
    M_Bradley
};

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Lab 3 — Image Binarization");
    resize(1200, 700);

    auto *central = new QWidget(this);
    setCentralWidget(central);

    // --- Controls ---
    m_openBtn  = new QPushButton("Open...", this);
    m_saveBtn  = new QPushButton("Save result...", this);
    m_applyBtn = new QPushButton("Apply", this);
    m_saveBtn->setEnabled(false);
    m_applyBtn->setEnabled(false);

    m_methodBox = new QComboBox(this);
    m_methodBox->addItem("Gavrilov (global)");
    m_methodBox->addItem("Otsu (global)");
    m_methodBox->addItem("Niblack (local)");
    m_methodBox->addItem("Sauvola (local)");
    m_methodBox->addItem("Wolf-Christian (local)");
    m_methodBox->addItem("Bradley-Roth (local)");

    m_windowSpin = new QSpinBox(this);
    m_windowSpin->setRange(3, 501);
    m_windowSpin->setSingleStep(2);
    m_windowSpin->setValue(15);

    m_kSpin = new QDoubleSpinBox(this);
    m_kSpin->setRange(-1.0, 1.0);
    m_kSpin->setSingleStep(0.05);
    m_kSpin->setDecimals(3);
    m_kSpin->setValue(-0.2);

    m_rSpin = new QDoubleSpinBox(this);
    m_rSpin->setRange(1.0, 1024.0);
    m_rSpin->setSingleStep(1.0);
    m_rSpin->setDecimals(2);
    m_rSpin->setValue(128.0);

    m_aSpin = new QDoubleSpinBox(this);
    m_aSpin->setRange(0.0, 1.0);
    m_aSpin->setSingleStep(0.05);
    m_aSpin->setDecimals(3);
    m_aSpin->setValue(0.5);

    m_windowLabel = new QLabel("Window size:", this);
    m_kLabel      = new QLabel("k:", this);
    m_rLabel      = new QLabel("R:", this);
    m_aLabel      = new QLabel("a:", this);

    auto *paramsBox = new QGroupBox("Parameters", this);
    auto *form = new QFormLayout(paramsBox);
    form->addRow("Method:", m_methodBox);
    form->addRow(m_windowLabel, m_windowSpin);
    form->addRow(m_kLabel, m_kSpin);
    form->addRow(m_rLabel, m_rSpin);
    form->addRow(m_aLabel, m_aSpin);

    auto *btnRow = new QHBoxLayout();
    btnRow->addWidget(m_openBtn);
    btnRow->addWidget(m_applyBtn);
    btnRow->addWidget(m_saveBtn);
    btnRow->addStretch();

    auto *leftPanel = new QVBoxLayout();
    leftPanel->addLayout(btnRow);
    leftPanel->addWidget(paramsBox);
    leftPanel->addStretch();

    // --- Image views ---
    m_originalLabel = new QLabel(this);
    m_originalLabel->setAlignment(Qt::AlignCenter);
    m_originalLabel->setBackgroundRole(QPalette::Base);
    m_originalLabel->setText("Open an image to begin");

    m_resultLabel = new QLabel(this);
    m_resultLabel->setAlignment(Qt::AlignCenter);
    m_resultLabel->setBackgroundRole(QPalette::Base);
    m_resultLabel->setText("Result");

    m_origScroll = new QScrollArea(this);
    m_origScroll->setWidget(m_originalLabel);
    m_origScroll->setWidgetResizable(true);

    m_resScroll = new QScrollArea(this);
    m_resScroll->setWidget(m_resultLabel);
    m_resScroll->setWidgetResizable(true);

    auto *origBox = new QGroupBox("Original", this);
    auto *ob = new QVBoxLayout(origBox); ob->addWidget(m_origScroll);
    auto *resBox = new QGroupBox("Binarized", this);
    auto *rb = new QVBoxLayout(resBox); rb->addWidget(m_resScroll);

    auto *imagesRow = new QHBoxLayout();
    imagesRow->addWidget(origBox, 1);
    imagesRow->addWidget(resBox, 1);

    auto *mainLayout = new QHBoxLayout(central);
    mainLayout->addLayout(leftPanel, 0);
    mainLayout->addLayout(imagesRow, 1);

    statusBar()->showMessage("Ready");

    // --- Connections ---
    connect(m_openBtn,  &QPushButton::clicked, this, &MainWindow::onOpen);
    connect(m_saveBtn,  &QPushButton::clicked, this, &MainWindow::onSave);
    connect(m_applyBtn, &QPushButton::clicked, this, &MainWindow::onApply);
    connect(m_methodBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onMethodChanged);

    onMethodChanged(m_methodBox->currentIndex());
}

void MainWindow::onMethodChanged(int idx) {
    updateParamVisibility();
    Q_UNUSED(idx);
}

void MainWindow::updateParamVisibility() {
    const int idx = m_methodBox->currentIndex();
    const bool global = (idx == M_Gavrilov || idx == M_Otsu);
    const bool needsWindow = !global;
    const bool needsK = (idx == M_Niblack || idx == M_Sauvola || idx == M_Bradley);
    const bool needsR = (idx == M_Sauvola);
    const bool needsA = (idx == M_Wolf);

    m_windowLabel->setVisible(needsWindow);
    m_windowSpin->setVisible(needsWindow);
    m_kLabel->setVisible(needsK);
    m_kSpin->setVisible(needsK);
    m_rLabel->setVisible(needsR);
    m_rSpin->setVisible(needsR);
    m_aLabel->setVisible(needsA);
    m_aSpin->setVisible(needsA);

    // Sensible default k per method
    switch (idx) {
        case M_Niblack: m_kSpin->setValue(-0.2); break;
        case M_Sauvola: m_kSpin->setValue(0.3);  break;
        case M_Bradley: m_kSpin->setValue(0.15); break;
        default: break;
    }
}

void MainWindow::onOpen() {
    QStringList exts;
    for (const QByteArray &b : QImageReader::supportedImageFormats())
        exts << QString("*.%1").arg(QString::fromLatin1(b));
    const QString filter = "Images (" + exts.join(' ') + ");;All files (*)";
    const QString path = QFileDialog::getOpenFileName(this, "Open image", QString(), filter);
    if (path.isEmpty()) return;

    QImage img(path);
    if (img.isNull()) {
        QMessageBox::warning(this, "Error", "Failed to load image: " + path);
        return;
    }
    m_original = Binarization::toGrayscale(img);
    m_result = QImage();

    m_originalLabel->setPixmap(QPixmap::fromImage(m_original));
    m_originalLabel->adjustSize();
    m_resultLabel->clear();
    m_resultLabel->setText("Press Apply");

    m_applyBtn->setEnabled(true);
    m_saveBtn->setEnabled(false);
    statusBar()->showMessage(QString("Loaded: %1 (%2x%3)")
                                 .arg(path).arg(m_original.width()).arg(m_original.height()));
}

void MainWindow::onSave() {
    if (m_result.isNull()) return;
    const QString path = QFileDialog::getSaveFileName(this, "Save result",
        "result.png", "PNG (*.png);;BMP (*.bmp);;JPEG (*.jpg *.jpeg)");
    if (path.isEmpty()) return;
    if (!m_result.save(path))
        QMessageBox::warning(this, "Error", "Failed to save image.");
    else
        statusBar()->showMessage("Saved: " + path, 5000);
}

void MainWindow::onApply() {
    if (m_original.isNull()) return;

    int window = m_windowSpin->value();
    if (window % 2 == 0) ++window;
    const double k = m_kSpin->value();
    const double R = m_rSpin->value();
    const double a = m_aSpin->value();

    QElapsedTimer timer; timer.start();
    QImage out;
    QString name;

    switch (m_methodBox->currentIndex()) {
        case M_Gavrilov: out = Binarization::gavrilov(m_original); name = "Gavrilov"; break;
        case M_Otsu:     out = Binarization::otsu(m_original);     name = "Otsu";     break;
        case M_Niblack:  out = Binarization::niblack(m_original, window, k);  name = "Niblack"; break;
        case M_Sauvola:  out = Binarization::sauvola(m_original, window, k, R); name = "Sauvola"; break;
        case M_Wolf:     out = Binarization::wolf(m_original, window, a);     name = "Wolf"; break;
        case M_Bradley:  out = Binarization::bradley(m_original, window, k);  name = "Bradley-Roth"; break;
        default: return;
    }
    const qint64 ms = timer.elapsed();

    m_result = out;
    m_resultLabel->setPixmap(QPixmap::fromImage(m_result));
    m_resultLabel->adjustSize();
    m_saveBtn->setEnabled(true);
    statusBar()->showMessage(QString("%1 done in %2 ms").arg(name).arg(ms));
}

void MainWindow::updateView() {}
