#include <QApplication>
#include <QLabel>
#include <QImage>
#include <QPixmap>
#include <QVBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QFileDialog>
#include <opencv2/opencv.hpp>

// cv::Mat 转 QImage
QImage cvMatToQImage(const cv::Mat &mat)
{
    if (mat.type() == CV_8UC3) { 
        QImage image(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_BGR888);
        return image.copy(); // 深拷贝，防止数据释放
    } else if (mat.type() == CV_8UC1) { 
        QImage image(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
        return image.copy();
    } else {
        throw std::runtime_error("不支持的 Mat 类型");
    }
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QWidget window;
    QLabel label;
    window.setWindowTitle("Qt5 Demo");
    window.resize(400, 600);

    // 读取图片（OpenCV）
    cv::Mat img = cv::imread("test.jpg"); // 这里换成你的图片路径
    if (img.empty()) {
        qDebug("无法读取图片！");
        return -1;
    }

    QPushButton btn("选择文件");
    QObject::connect(&btn, &QPushButton::clicked, [&]() {
        QString filePath = QFileDialog::getOpenFileName(
            nullptr,
            "chose picture",
            "/mnt/c/Users/d0x13/Pictures",
            "图片文件 (*.png *.jpg *.jpeg *.bmp);;所有文件 (*.*)"
        );

        if (!filePath.isEmpty()) {
            QMessageBox::information(nullptr, "你选择的文件", filePath);
            
            cv::Mat img = cv::imread(filePath.toStdString());
            QImage qimg = cvMatToQImage(img);
            label.setPixmap(QPixmap::fromImage(qimg));
        }
    });

    // 转换成 QImage
    QImage qimg = cvMatToQImage(img);

    // 用 QLabel 显示
    label.setPixmap(QPixmap::fromImage(qimg));

    QVBoxLayout *mainLayout = new QVBoxLayout(&window);
    mainLayout->addWidget(&btn);
    mainLayout->addWidget(&label);

    window.show();
    return app.exec();
}
