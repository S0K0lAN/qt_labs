#include "mainwindow.h"

#include "imageview.h"
#include "histogramwidget.h"
#include "curveeditor.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTextStream>
#include <QToolBar>
#include <QVBoxLayout>
#include <QFile>
#include <QRegularExpression>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildUi();

    m_recomputeTimer.setSingleShot(true);
    m_recomputeTimer.setInterval(15); // ~60 FPS
    connect(&m_recomputeTimer, &QTimer::timeout, this, &MainWindow::applyLutNow);

    statusBar()->showMessage(QStringLiteral(
        "ЛКМ — добавить/двигать точку, ПКМ — удалить, двойной клик — сброс"));
}

void MainWindow::buildUi()
{
    // ---- Меню ----
    auto *fileMenu = menuBar()->addMenu(QStringLiteral("&Файл"));
    fileMenu->addAction(QStringLiteral("Открыть изображение..."),
                        QKeySequence::Open, this, &MainWindow::onOpen);
    fileMenu->addAction(QStringLiteral("Сохранить результат..."),
                        QKeySequence::Save, this, &MainWindow::onSave);
    fileMenu->addSeparator();
    fileMenu->addAction(QStringLiteral("Загрузить кривую из файла..."),
                        this, &MainWindow::onLoadCurve);
    fileMenu->addAction(QStringLiteral("Сохранить кривую в файл..."),
                        this, &MainWindow::onSaveCurve);
    fileMenu->addSeparator();
    fileMenu->addAction(QStringLiteral("Выход"), QKeySequence::Quit, qApp, &QApplication::quit);

    auto *presetsMenu = menuBar()->addMenu(QStringLiteral("&Пресеты"));
    auto addPreset = [&](const QString &title, void (CurveEditor::*fn)()) {
        QAction *a = presetsMenu->addAction(title);
        connect(a, &QAction::triggered, this, [this, fn]{ (m_curve->*fn)(); });
    };
    addPreset(QStringLiteral("Identity (s = r)"),       &CurveEditor::presetIdentity);
    addPreset(QStringLiteral("Square (s = 255·(r/255)²)"), &CurveEditor::presetSquare);
    addPreset(QStringLiteral("Sqrt (s = 255·√(r/255))"),   &CurveEditor::presetSqrt);
    addPreset(QStringLiteral("Invert (s = 255 - r)"),   &CurveEditor::presetInvert);
    addPreset(QStringLiteral("Повышение контраста (S)"), &CurveEditor::presetContrastUp);
    addPreset(QStringLiteral("Понижение контраста"),    &CurveEditor::presetContrastDown);

    // ---- Центральные виджеты ----
    m_srcView = new ImageView(this);
    m_dstView = new ImageView(this);
    m_srcHist = new HistogramWidget(this);
    m_dstHist = new HistogramWidget(this);
    m_curve   = new CurveEditor(this);

    connect(m_curve, &CurveEditor::curveChanged, this, &MainWindow::onCurveChanged);

    // Левая колонка — исходник + гистограмма.
    auto *leftBox = new QGroupBox(QStringLiteral("Исходное изображение"));
    auto *leftLayout = new QVBoxLayout(leftBox);
    leftLayout->addWidget(m_srcView, 1);
    leftLayout->addWidget(new QLabel(QStringLiteral("Гистограмма (исходник):")));
    leftLayout->addWidget(m_srcHist);

    // Правая колонка — результат + гистограмма.
    auto *rightBox = new QGroupBox(QStringLiteral("Результат"));
    auto *rightLayout = new QVBoxLayout(rightBox);
    rightLayout->addWidget(m_dstView, 1);
    rightLayout->addWidget(new QLabel(QStringLiteral("Гистограмма (результат):")));
    rightLayout->addWidget(m_dstHist);

    // Правее — кривая и управление.
    auto *curveBox = new QGroupBox(QStringLiteral("Градационная кривая"));
    auto *curveLayout = new QVBoxLayout(curveBox);
    curveLayout->addWidget(m_curve, 1);

    m_interpCombo = new QComboBox(this);
    m_interpCombo->addItem(QStringLiteral("Линейная интерполяция"), int(CurveEditor::Linear));
    m_interpCombo->addItem(QStringLiteral("Catmull-Rom (кубическая)"), int(CurveEditor::CatmullRom));
    m_interpCombo->setCurrentIndex(1);
    connect(m_interpCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onInterpModeChanged);

    m_realtimeCheck = new QCheckBox(QStringLiteral("Применять в реальном времени"));
    m_realtimeCheck->setChecked(true);
    connect(m_realtimeCheck, &QCheckBox::toggled, this, &MainWindow::onRealtimeToggled);

    auto *applyBtn = new QPushButton(QStringLiteral("Применить"));
    connect(applyBtn, &QPushButton::clicked, this, &MainWindow::applyLutNow);

    auto *resetBtn = new QPushButton(QStringLiteral("Сбросить кривую (y = x)"));
    connect(resetBtn, &QPushButton::clicked, this, [this]{ m_curve->presetIdentity(); });

    curveLayout->addWidget(new QLabel(QStringLiteral("Тип интерполяции:")));
    curveLayout->addWidget(m_interpCombo);
    curveLayout->addWidget(m_realtimeCheck);
    curveLayout->addWidget(applyBtn);
    curveLayout->addWidget(resetBtn);

    auto *central = new QWidget(this);
    auto *main = new QHBoxLayout(central);
    main->addWidget(leftBox, 1);
    main->addWidget(rightBox, 1);
    main->addWidget(curveBox, 0);
    setCentralWidget(central);
}

void MainWindow::onOpen()
{
    const QString filter = QStringLiteral(
        "Изображения (*.png *.jpg *.jpeg *.bmp *.tif *.tiff *.webp);;Все файлы (*)");
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Открыть изображение"), QString(), filter);
    if (path.isEmpty()) return;

    QImageReader reader(path);
    reader.setAutoTransform(true);
    QImage img = reader.read();
    if (img.isNull()) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             QStringLiteral("Не удалось открыть файл:\n%1").arg(reader.errorString()));
        return;
    }
    // Приводим к ARGB32, чтобы ускорить дальнейший доступ к пикселям.
    m_src = img.convertToFormat(QImage::Format_ARGB32);
    m_srcView->setImage(m_src);
    m_srcHist->setImage(m_src);
    recomputeProcessed();
    statusBar()->showMessage(QStringLiteral("Загружено: %1 × %2").arg(m_src.width()).arg(m_src.height()), 5000);
}

void MainWindow::onSave()
{
    if (m_dst.isNull()) {
        QMessageBox::information(this, QStringLiteral("Сохранение"),
                                 QStringLiteral("Сначала откройте изображение."));
        return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Сохранить результат"), QStringLiteral("result.png"),
        QStringLiteral("PNG (*.png);;JPEG (*.jpg);;BMP (*.bmp)"));
    if (path.isEmpty()) return;
    if (!m_dst.save(path)) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             QStringLiteral("Не удалось сохранить файл."));
    }
}

void MainWindow::onSaveCurve()
{
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Сохранить кривую"), QStringLiteral("curve.txt"),
        QStringLiteral("Текст (*.txt);;Все файлы (*)"));
    if (path.isEmpty()) return;

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"), QStringLiteral("Не удалось открыть файл для записи."));
        return;
    }
    QTextStream ts(&f);
    ts << "# r s\n";
    for (const QPointF &p : m_curve->points()) {
        ts << p.x() << ' ' << p.y() << '\n';
    }
}

void MainWindow::onLoadCurve()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Загрузить кривую"), QString(),
        QStringLiteral("Текст (*.txt);;Все файлы (*)"));
    if (path.isEmpty()) return;

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"), QStringLiteral("Не удалось открыть файл."));
        return;
    }
    QVector<QPointF> pts;
    QTextStream ts(&f);
    while (!ts.atEnd()) {
        const QString line = ts.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#')) continue;
        const QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 2) continue;
        bool ok1 = false, ok2 = false;
        const double r = parts[0].toDouble(&ok1);
        const double s = parts[1].toDouble(&ok2);
        if (ok1 && ok2) pts.push_back(QPointF(r, s));
    }
    if (pts.size() < 2) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             QStringLiteral("В файле меньше двух валидных точек."));
        return;
    }
    m_curve->setPoints(pts);
}

void MainWindow::onPresetTriggered() { /* через лямбды */ }

void MainWindow::onCurveChanged()
{
    if (m_realtime) {
        if (!m_recomputeTimer.isActive()) m_recomputeTimer.start();
    }
}

void MainWindow::onInterpModeChanged(int idx)
{
    const int mode = m_interpCombo->itemData(idx).toInt();
    m_curve->setInterpolation(static_cast<CurveEditor::InterpMode>(mode));
}

void MainWindow::onRealtimeToggled(bool on)
{
    m_realtime = on;
    if (on) applyLutNow();
}

void MainWindow::applyLutTo(const QImage &src, QImage &dst) const
{
    if (src.isNull()) { dst = QImage(); return; }
    if (dst.size() != src.size() || dst.format() != QImage::Format_ARGB32) {
        dst = QImage(src.size(), QImage::Format_ARGB32);
    }
    const auto &lut = m_curve->lut();
    const int w = src.width();
    const int h = src.height();

    // Прямой доступ к памяти — быстро для больших изображений.
    for (int y = 0; y < h; ++y) {
        const QRgb *in  = reinterpret_cast<const QRgb *>(src.constScanLine(y));
        QRgb *out = reinterpret_cast<QRgb *>(dst.scanLine(y));
        for (int x = 0; x < w; ++x) {
            const QRgb p = in[x];
            const int r = lut[qRed(p)];
            const int g = lut[qGreen(p)];
            const int b = lut[qBlue(p)];
            out[x] = qRgba(r, g, b, qAlpha(p));
        }
    }
}

void MainWindow::recomputeProcessed()
{
    applyLutTo(m_src, m_dst);
    m_dstView->setImage(m_dst);
    m_dstHist->setImage(m_dst);
}

void MainWindow::applyLutNow()
{
    recomputeProcessed();
}
