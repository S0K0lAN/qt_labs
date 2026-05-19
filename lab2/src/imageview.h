#pragma once

#include <QWidget>
#include <QImage>

// Простой виджет для отображения изображения с сохранением пропорций.
class ImageView : public QWidget
{
    Q_OBJECT
public:
    explicit ImageView(QWidget *parent = nullptr);

    void setImage(const QImage &img);
    const QImage &image() const { return m_image; }

    QSize sizeHint() const override { return QSize(400, 300); }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QImage m_image;
};
