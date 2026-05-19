#include "mainwindow.h"
#include "imagefilter.h"

#include <QAction>
#include <QApplication>
#include <QFileDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QPixmap>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("Лабораторная 4 — Фильтрация изображений");
    resize(1200, 800);

    // === Меню ===
    QMenu *fileMenu = menuBar()->addMenu("Файл");
    QAction *openAct = fileMenu->addAction("Открыть...");
    QAction *saveAct = fileMenu->addAction("Сохранить...");
    QAction *resetAct = fileMenu->addAction("Сбросить");
    fileMenu->addSeparator();
    QAction *exitAct = fileMenu->addAction("Выход");
    connect(openAct, &QAction::triggered, this, &MainWindow::onOpen);
    connect(saveAct, &QAction::triggered, this, &MainWindow::onSave);
    connect(resetAct, &QAction::triggered, this, &MainWindow::onReset);
    connect(exitAct, &QAction::triggered, this, &QWidget::close);

    // === Центральная область ===
    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    m_imageLabel = new QLabel;
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setBackgroundRole(QPalette::Base);
    m_imageLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);

    m_scroll = new QScrollArea;
    m_scroll->setBackgroundRole(QPalette::Dark);
    m_scroll->setWidget(m_imageLabel);
    m_scroll->setWidgetResizable(true);

    // === Панель управления ===
    QGroupBox *linearBox = new QGroupBox("Линейная фильтрация");
    QVBoxLayout *linVL = new QVBoxLayout(linearBox);

    QHBoxLayout *sizeRow = new QHBoxLayout;
    m_rowsSpin = new QSpinBox;
    m_rowsSpin->setRange(1, 31);
    m_rowsSpin->setSingleStep(2);
    m_rowsSpin->setValue(3);
    m_colsSpin = new QSpinBox;
    m_colsSpin->setRange(1, 31);
    m_colsSpin->setSingleStep(2);
    m_colsSpin->setValue(3);
    sizeRow->addWidget(new QLabel("Строк:"));
    sizeRow->addWidget(m_rowsSpin);
    sizeRow->addWidget(new QLabel("Столбцов:"));
    sizeRow->addWidget(m_colsSpin);
    linVL->addLayout(sizeRow);

    m_kernelTable = new QTableWidget;
    m_kernelTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_kernelTable->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_kernelTable->horizontalHeader()->setVisible(false);
    m_kernelTable->verticalHeader()->setVisible(false);
    m_kernelTable->setMinimumSize(280, 280);
    linVL->addWidget(m_kernelTable);

    QHBoxLayout *gaussRow = new QHBoxLayout;
    m_gaussSizeSpin = new QSpinBox;
    m_gaussSizeSpin->setRange(1, 31);
    m_gaussSizeSpin->setSingleStep(2);
    m_gaussSizeSpin->setValue(13);
    m_gaussSigmaSpin = new QDoubleSpinBox;
    m_gaussSigmaSpin->setRange(0.1, 100.0);
    m_gaussSigmaSpin->setSingleStep(0.1);
    m_gaussSigmaSpin->setDecimals(2);
    m_gaussSigmaSpin->setValue(3.0);
    QPushButton *gaussBtn = new QPushButton("Заполнить ядро Гаусса");
    gaussRow->addWidget(new QLabel("Размер:"));
    gaussRow->addWidget(m_gaussSizeSpin);
    gaussRow->addWidget(new QLabel("σ:"));
    gaussRow->addWidget(m_gaussSigmaSpin);
    linVL->addLayout(gaussRow);
    linVL->addWidget(gaussBtn);

    QPushButton *applyLinBtn = new QPushButton("Применить линейный фильтр");
    linVL->addWidget(applyLinBtn);

    QGroupBox *medBox = new QGroupBox("Медианная фильтрация");
    QFormLayout *medForm = new QFormLayout(medBox);
    m_medianSpin = new QSpinBox;
    m_medianSpin->setRange(1, 31);
    m_medianSpin->setSingleStep(2);
    m_medianSpin->setValue(3);
    medForm->addRow("Размер окна:", m_medianSpin);
    QPushButton *applyMedBtn = new QPushButton("Применить медианный фильтр");
    medForm->addRow(applyMedBtn);

    QPushButton *resetBtn = new QPushButton("Сбросить к оригиналу");

    QVBoxLayout *rightVL = new QVBoxLayout;
    rightVL->addWidget(linearBox);
    rightVL->addWidget(medBox);
    rightVL->addWidget(resetBtn);
    rightVL->addStretch();

    QWidget *rightPanel = new QWidget;
    rightPanel->setLayout(rightVL);
    rightPanel->setFixedWidth(380);

    QHBoxLayout *mainHL = new QHBoxLayout(central);
    mainHL->addWidget(m_scroll, 1);
    mainHL->addWidget(rightPanel);

    connect(m_rowsSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onKernelSizeChanged);
    connect(m_colsSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onKernelSizeChanged);
    connect(applyLinBtn, &QPushButton::clicked, this, &MainWindow::onApplyLinear);
    connect(applyMedBtn, &QPushButton::clicked, this, &MainWindow::onApplyMedian);
    connect(gaussBtn, &QPushButton::clicked, this, &MainWindow::onFillGauss);
    connect(resetBtn, &QPushButton::clicked, this, &MainWindow::onReset);

    rebuildKernelTable(3, 3);
    // По умолчанию — ядро-идентичность.
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            m_kernelTable->item(i, j)->setText((i == 1 && j == 1) ? "1" : "0");

    statusBar()->showMessage("Откройте изображение через меню Файл → Открыть");
}

void MainWindow::rebuildKernelTable(int rows, int cols)
{
    if (rows % 2 == 0) rows += 1;
    if (cols % 2 == 0) cols += 1;
    m_kernelTable->blockSignals(true);
    m_kernelTable->setRowCount(rows);
    m_kernelTable->setColumnCount(cols);
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            QTableWidgetItem *it = m_kernelTable->item(i, j);
            if (!it) {
                it = new QTableWidgetItem("0");
                it->setTextAlignment(Qt::AlignCenter);
                m_kernelTable->setItem(i, j, it);
            }
        }
    }
    m_kernelTable->blockSignals(false);
}

void MainWindow::onKernelSizeChanged()
{
    int r = m_rowsSpin->value();
    int c = m_colsSpin->value();
    if (r % 2 == 0) { r += 1; m_rowsSpin->blockSignals(true); m_rowsSpin->setValue(r); m_rowsSpin->blockSignals(false); }
    if (c % 2 == 0) { c += 1; m_colsSpin->blockSignals(true); m_colsSpin->setValue(c); m_colsSpin->blockSignals(false); }
    rebuildKernelTable(r, c);
}

std::vector<std::vector<double>> MainWindow::readKernel() const
{
    int r = m_kernelTable->rowCount();
    int c = m_kernelTable->columnCount();
    std::vector<std::vector<double>> k(r, std::vector<double>(c, 0.0));
    for (int i = 0; i < r; ++i) {
        for (int j = 0; j < c; ++j) {
            QTableWidgetItem *it = m_kernelTable->item(i, j);
            if (!it) continue;
            bool ok = false;
            QString txt = it->text().trimmed().replace(',', '.');
            double v = txt.toDouble(&ok);
            k[i][j] = ok ? v : 0.0;
        }
    }
    return k;
}

void MainWindow::writeKernel(const std::vector<std::vector<double>> &k)
{
    int r = static_cast<int>(k.size());
    int c = r > 0 ? static_cast<int>(k[0].size()) : 0;
    m_rowsSpin->blockSignals(true);
    m_colsSpin->blockSignals(true);
    m_rowsSpin->setValue(r);
    m_colsSpin->setValue(c);
    m_rowsSpin->blockSignals(false);
    m_colsSpin->blockSignals(false);
    rebuildKernelTable(r, c);
    for (int i = 0; i < r; ++i) {
        for (int j = 0; j < c; ++j) {
            QTableWidgetItem *it = m_kernelTable->item(i, j);
            it->setText(QString::number(k[i][j], 'g', 4));
        }
    }
}

void MainWindow::displayImage(const QImage &img)
{
    if (img.isNull()) return;
    m_imageLabel->setPixmap(QPixmap::fromImage(img));
    m_imageLabel->adjustSize();
}

void MainWindow::onOpen()
{
    QString fn = QFileDialog::getOpenFileName(this, "Открыть изображение", QString(),
        "Изображения (*.png *.jpg *.jpeg *.bmp *.gif)");
    if (fn.isEmpty()) return;
    QImage img(fn);
    if (img.isNull()) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть изображение");
        return;
    }
    m_original = img.convertToFormat(QImage::Format_ARGB32);
    m_current = m_original;
    displayImage(m_current);
    statusBar()->showMessage(QString("Открыто: %1×%2").arg(img.width()).arg(img.height()));
}

void MainWindow::onSave()
{
    if (m_current.isNull()) return;
    QString fn = QFileDialog::getSaveFileName(this, "Сохранить изображение", "result.png",
        "PNG (*.png);;JPEG (*.jpg)");
    if (fn.isEmpty()) return;
    if (!m_current.save(fn))
        QMessageBox::warning(this, "Ошибка", "Не удалось сохранить файл");
}

void MainWindow::onReset()
{
    if (m_original.isNull()) return;
    m_current = m_original;
    displayImage(m_current);
    statusBar()->showMessage("Сброшено к оригиналу");
}

void MainWindow::onApplyLinear()
{
    if (m_current.isNull()) {
        QMessageBox::information(this, "Нет изображения", "Сначала откройте изображение");
        return;
    }
    auto k = readKernel();
    QApplication::setOverrideCursor(Qt::WaitCursor);
    m_current = ImageFilter::applyLinear(m_current, k);
    QApplication::restoreOverrideCursor();
    displayImage(m_current);
    statusBar()->showMessage(QString("Линейный фильтр %1×%2 применён")
        .arg(k.size()).arg(k.empty() ? 0 : k[0].size()));
}

void MainWindow::onApplyMedian()
{
    if (m_current.isNull()) {
        QMessageBox::information(this, "Нет изображения", "Сначала откройте изображение");
        return;
    }
    int w = m_medianSpin->value();
    if (w % 2 == 0) { w += 1; m_medianSpin->setValue(w); }
    QApplication::setOverrideCursor(Qt::WaitCursor);
    m_current = ImageFilter::applyMedian(m_current, w);
    QApplication::restoreOverrideCursor();
    displayImage(m_current);
    statusBar()->showMessage(QString("Медианный фильтр %1×%1 применён").arg(w));
}

void MainWindow::onFillGauss()
{
    int sz = m_gaussSizeSpin->value();
    if (sz % 2 == 0) { sz += 1; m_gaussSizeSpin->setValue(sz); }
    double sigma = m_gaussSigmaSpin->value();
    auto k = ImageFilter::makeGaussianKernel(sz, sigma);
    writeKernel(k);
    statusBar()->showMessage(QString("Ядро Гаусса %1×%1, σ=%2 сформировано").arg(sz).arg(sigma));
}
