#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QGroupBox>
#include <QFormLayout>
#include <QApplication>
#include <QPixmap>

static QPixmap toPreview(const QImage &img, int maxSide = 320) {
    if (img.isNull()) return QPixmap();
    return QPixmap::fromImage(img).scaled(maxSide, maxSide,
                                          Qt::KeepAspectRatio,
                                          Qt::SmoothTransformation);
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Lab 5 - Fourier Frequency Filtering");

    auto *central = new QWidget(this);
    auto *mainLayout = new QHBoxLayout(central);

    // Left side: 2x2 grid of image views
    auto *gridBox = new QWidget(central);
    auto *grid = new QGridLayout(gridBox);

    m_lblOriginal = new QLabel("Original");
    m_lblSpectrum = new QLabel("Spectrum (Fourier)");
    m_lblMask     = new QLabel("Filter mask");
    m_lblResult   = new QLabel("Result");
    for (auto *l : {m_lblOriginal, m_lblSpectrum, m_lblMask, m_lblResult}) {
        l->setAlignment(Qt::AlignCenter);
        l->setMinimumSize(320, 320);
        l->setFrameShape(QFrame::Box);
    }
    grid->addWidget(new QLabel("Original"), 0, 0);
    grid->addWidget(new QLabel("Fourier spectrum"), 0, 1);
    grid->addWidget(new QLabel("Filter mask"), 2, 0);
    grid->addWidget(new QLabel("Result"), 2, 1);
    grid->addWidget(m_lblOriginal, 1, 0);
    grid->addWidget(m_lblSpectrum, 1, 1);
    grid->addWidget(m_lblMask,     3, 0);
    grid->addWidget(m_lblResult,   3, 1);

    mainLayout->addWidget(gridBox, 1);

    // Right side: control panel
    auto *ctrl = new QWidget(central);
    auto *ctrlLayout = new QVBoxLayout(ctrl);

    m_btnLoad = new QPushButton("Load image...");
    m_btnSave = new QPushButton("Save result...");
    ctrlLayout->addWidget(m_btnLoad);
    ctrlLayout->addWidget(m_btnSave);

    auto *filterBox = new QGroupBox("Filter");
    auto *fl = new QFormLayout(filterBox);
    m_cbFilter = new QComboBox;
    m_cbFilter->addItem("None",        (int)Filters::None);
    m_cbFilter->addItem("Low-pass",    (int)Filters::LowPass);
    m_cbFilter->addItem("High-pass",   (int)Filters::HighPass);
    m_cbFilter->addItem("Band-reject", (int)Filters::BandReject);
    m_cbFilter->addItem("Band-pass",   (int)Filters::BandPass);
    m_cbFilter->addItem("Notch-reject (narrow-band)", (int)Filters::NotchReject);
    m_cbFilter->addItem("Notch-pass   (narrow-band)", (int)Filters::NotchPass);
    fl->addRow("Type:", m_cbFilter);

    m_sbR1 = new QDoubleSpinBox; m_sbR1->setRange(0, 5000); m_sbR1->setValue(30);
    m_sbR2 = new QDoubleSpinBox; m_sbR2->setRange(0, 5000); m_sbR2->setValue(80);
    m_lblR1 = new QLabel("Radius r1:");
    m_lblR2 = new QLabel("Radius r2:");
    fl->addRow(m_lblR1, m_sbR1);
    fl->addRow(m_lblR2, m_sbR2);

    // Notch controls
    m_lblNotch = new QLabel("Notch points (u,v offsets from center, radius):");
    m_lstNotches = new QListWidget;
    m_lstNotches->setMaximumHeight(120);
    m_sbNu = new QDoubleSpinBox; m_sbNu->setRange(-5000, 5000); m_sbNu->setValue(50);
    m_sbNv = new QDoubleSpinBox; m_sbNv->setRange(-5000, 5000); m_sbNv->setValue(0);
    m_sbNr = new QDoubleSpinBox; m_sbNr->setRange(0, 5000);     m_sbNr->setValue(8);
    m_btnAddNotch = new QPushButton("Add notch");
    m_btnRemoveNotch = new QPushButton("Remove selected");
    auto *nrow = new QHBoxLayout;
    nrow->addWidget(new QLabel("u:")); nrow->addWidget(m_sbNu);
    nrow->addWidget(new QLabel("v:")); nrow->addWidget(m_sbNv);
    nrow->addWidget(new QLabel("r:")); nrow->addWidget(m_sbNr);
    auto *nwrap = new QWidget; nwrap->setLayout(nrow);
    fl->addRow(m_lblNotch);
    fl->addRow(nwrap);
    fl->addRow(m_btnAddNotch, m_btnRemoveNotch);
    fl->addRow(m_lstNotches);

    ctrlLayout->addWidget(filterBox);

    m_btnApply = new QPushButton("Apply filter");
    ctrlLayout->addWidget(m_btnApply);

    m_lblStatus = new QLabel("Load an image to start");
    m_lblStatus->setWordWrap(true);
    ctrlLayout->addWidget(m_lblStatus);
    ctrlLayout->addStretch();

    ctrl->setMinimumWidth(380);
    mainLayout->addWidget(ctrl);

    setCentralWidget(central);

    connect(m_btnLoad, &QPushButton::clicked, this, &MainWindow::onLoadImage);
    connect(m_btnSave, &QPushButton::clicked, this, &MainWindow::onSaveResult);
    connect(m_btnApply, &QPushButton::clicked, this, &MainWindow::onApplyFilter);
    connect(m_cbFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onFilterTypeChanged);
    connect(m_btnAddNotch, &QPushButton::clicked, this, &MainWindow::onAddNotch);
    connect(m_btnRemoveNotch, &QPushButton::clicked, this, &MainWindow::onRemoveNotch);
    connect(m_sbR1, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double){ refreshMaskPreview(); });
    connect(m_sbR2, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double){ refreshMaskPreview(); });

    onFilterTypeChanged(m_cbFilter->currentIndex());
    resize(1400, 900);
}

void MainWindow::setStatus(const QString &s) {
    m_lblStatus->setText(s);
    QApplication::processEvents();
}

void MainWindow::onLoadImage() {
    QString path = QFileDialog::getOpenFileName(this, "Open image", QString(),
                                                "Images (*.png *.jpg *.jpeg *.bmp *.tif *.tiff)");
    if (path.isEmpty()) return;
    QImage img(path);
    if (img.isNull()) {
        QMessageBox::warning(this, "Error", "Failed to load image.");
        return;
    }
    if (img.format() != QImage::Format_RGB32 && img.format() != QImage::Format_ARGB32)
        img = img.convertToFormat(QImage::Format_RGB32);

    if (img.width() > 512 || img.height() > 512) {
        auto r = QMessageBox::question(this, "Large image",
            QString("Image is %1x%2. Fourier processing may be slow. Downscale to fit 512?")
              .arg(img.width()).arg(img.height()),
            QMessageBox::Yes | QMessageBox::No);
        if (r == QMessageBox::Yes) {
            img = img.scaled(512, 512, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
    }

    m_original = img;
    m_H = img.height();
    m_W = img.width();
    m_haveSpectrum = false;
    m_processed = QImage();
    m_lblOriginal->setPixmap(toPreview(m_original));
    m_lblSpectrum->setText("(computing...)");
    m_lblMask->clear();
    m_lblResult->clear();
    setStatus(QString("Loaded %1x%2. Computing FFT...").arg(m_W).arg(m_H));
    onComputeFFT();
}

void MainWindow::onComputeFFT() {
    if (m_original.isNull()) return;
    auto channels = Fourier::imageToChannels(m_original);
    m_spectrum.clear();
    m_spectrum.resize(3);
    int Hp = 0, Wp = 0;
    for (int c = 0; c < 3; ++c) {
        m_spectrum[c] = Fourier::forward2D(channels[c], Hp, Wp);
    }
    m_Hp = Hp;
    m_Wp = Wp;
    m_haveSpectrum = true;
    QImage spec = Fourier::spectrumToImage(m_spectrum, m_H, m_W);
    m_lblSpectrum->setPixmap(toPreview(spec));
    setStatus(QString("FFT done. Padded size: %1x%2.").arg(m_Wp).arg(m_Hp));
    refreshMaskPreview();
}

Filters::FilterParams MainWindow::currentParams() const {
    Filters::FilterParams p;
    p.type = (Filters::FilterType)m_cbFilter->currentData().toInt();
    p.r1 = m_sbR1->value();
    p.r2 = m_sbR2->value();
    for (int i = 0; i < m_lstNotches->count(); ++i) {
        QVariant v = m_lstNotches->item(i)->data(Qt::UserRole);
        QList<QVariant> lst = v.toList();
        Filters::NotchPoint n;
        n.u = lst[0].toDouble();
        n.v = lst[1].toDouble();
        n.r = lst[2].toDouble();
        p.notches.push_back(n);
    }
    return p;
}

void MainWindow::onFilterTypeChanged(int) {
    auto t = (Filters::FilterType)m_cbFilter->currentData().toInt();
    bool needR1 = (t == Filters::LowPass || t == Filters::HighPass ||
                   t == Filters::BandReject || t == Filters::BandPass);
    bool needR2 = (t == Filters::BandReject || t == Filters::BandPass);
    bool needNotch = (t == Filters::NotchReject || t == Filters::NotchPass);
    m_lblR1->setVisible(needR1); m_sbR1->setVisible(needR1);
    m_lblR2->setVisible(needR2); m_sbR2->setVisible(needR2);
    m_lblNotch->setVisible(needNotch);
    m_lstNotches->setVisible(needNotch);
    m_sbNu->setVisible(needNotch); m_sbNv->setVisible(needNotch); m_sbNr->setVisible(needNotch);
    m_btnAddNotch->setVisible(needNotch); m_btnRemoveNotch->setVisible(needNotch);
    refreshMaskPreview();
}

void MainWindow::onAddNotch() {
    Filters::NotchPoint n;
    n.u = m_sbNu->value();
    n.v = m_sbNv->value();
    n.r = m_sbNr->value();
    auto *item = new QListWidgetItem(QString("u=%1 v=%2 r=%3")
                                     .arg(n.u).arg(n.v).arg(n.r));
    QList<QVariant> lst{ n.u, n.v, n.r };
    item->setData(Qt::UserRole, lst);
    m_lstNotches->addItem(item);
    refreshMaskPreview();
}

void MainWindow::onRemoveNotch() {
    auto items = m_lstNotches->selectedItems();
    for (auto *it : items) delete it;
    refreshMaskPreview();
}

void MainWindow::refreshMaskPreview() {
    if (!m_haveSpectrum) return;
    auto p = currentParams();
    auto mask = Filters::buildMask(m_Hp, m_Wp, p);
    QImage img = Filters::maskToImage(mask, m_H, m_W);
    m_lblMask->setPixmap(toPreview(img));
}

void MainWindow::onApplyFilter() {
    if (!m_haveSpectrum) {
        QMessageBox::information(this, "Info", "Load an image first.");
        return;
    }
    setStatus("Applying filter and computing inverse FFT...");
    auto p = currentParams();
    auto mask = Filters::buildMask(m_Hp, m_Wp, p);
    std::vector<std::vector<std::vector<double>>> outCh(3);
    for (int c = 0; c < 3; ++c) {
        auto spec = m_spectrum[c]; // copy
        Filters::applyMask(spec, mask);
        outCh[c] = Fourier::inverse2D(spec, m_H, m_W);
    }
    m_processed = Fourier::channelsToImage(outCh, m_H, m_W);
    m_lblResult->setPixmap(toPreview(m_processed));
    QImage maskImg = Filters::maskToImage(mask, m_H, m_W);
    m_lblMask->setPixmap(toPreview(maskImg));
    setStatus("Done.");
}

void MainWindow::onSaveResult() {
    if (m_processed.isNull()) {
        QMessageBox::information(this, "Info", "Nothing to save - apply a filter first.");
        return;
    }
    QString path = QFileDialog::getSaveFileName(this, "Save result", "result.png",
                                                "PNG (*.png);;JPEG (*.jpg)");
    if (path.isEmpty()) return;
    if (!m_processed.save(path)) {
        QMessageBox::warning(this, "Error", "Failed to save.");
    } else {
        setStatus("Saved: " + path);
    }
}
