#include <QApplication>
#include <QLabel>
#include <QImage>
#include <QPixmap>
#include <QVBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QFileDialog>
#include <QCheckBox>
#include <QGroupBox>

#include <string>
#include <opencv2/opencv.hpp>
#include <spdlog/spdlog.h>



class YuvImage {
public:
    static constexpr int R = 0, G = 1, B = 2;
    static constexpr int Y = 0, U = 1, V = 2;
    static void rgb2yuv(uint8_t *rgb, float *yuv) {
        yuv[Y] = 0.114 * rgb[B] + 0.587 * rgb[G] + 0.299 * rgb[R];
        yuv[U] = -0.14713 * rgb[R] - 0.28886 * rgb[G] + 0.436 * rgb[B] + 128.0;
        yuv[V] = 0.615 * rgb[R] - 0.51499 * rgb[G] - 0.10001 * rgb[B] + 128.0;
    }

    static void yuv2rgb(float *yuv, uint8_t *rgb) {
        rgb[R] = yuv[Y] + 1.402 * (yuv[V] - 128);
        rgb[G] = yuv[Y] - 0.344136 * (yuv[U] - 128) - 0.714136 * (yuv[V] - 128);
        rgb[B] = yuv[Y] + 1.772 * (yuv[U] - 128);
    }

public:
    YuvImage() {};

    void read_image(const std::string &file_path) {
        cv::Mat img = read_mat(file_path);
        construct_yuv(img);
    }

    cv::Mat read_mat(const std::string &file_path) {
        // todo: 文件存在？
        spdlog::info("读取图片：{}", file_path);

        cv::Mat img = cv::imread(file_path, cv::IMREAD_UNCHANGED);
        // todo: 读取判断
        spdlog::info("图片原始形状: [{}, {}, {}]", img.rows, img.cols, img.channels());

        if (img.channels() == 4) {
            cv::cvtColor(img, img, cv::COLOR_BGRA2RGB);
        } else if (img.channels() == 3) {
            cv::cvtColor(img, img, cv::COLOR_BGR2RGB);
        } else if (img.channels() == 1) {
            cv::cvtColor(img, img, cv::COLOR_GRAY2RGB);
        }
        // todo: 通道数为其他值？
        
        spdlog::info("图片处理后形状: [{}, {}, {}]", img.rows, img.cols, img.channels());

        return img;
    }

    void construct_yuv(cv::Mat &img) {
        yuv_.release();
        yuv_.create(img.rows, img.cols, CV_32FC3);
        yuv_.setTo(cv::Scalar(0.0, 0.0, 0.0));
        
        spdlog::info("YUV存储形状: [{}, {}, {}]", yuv_.rows, yuv_.cols, yuv_.channels());

        for (int i = 0; i < img.rows; i++) {
            for (int j = 0; j < img.cols; j++) {
                rgb2yuv(img.at<cv::Vec3b>(i, j).val, yuv_.at<cv::Vec3f>(i, j).val);
            }
        }
    }

    QImage to_qimage(int y = 1, int u = 1, int v = 1) {
        cv::Mat img(yuv_.rows, yuv_.cols, CV_8UC3, cv::Scalar{0, 0, 0});

        for (int i = 0; i < yuv_.rows; i++) {
            for (int j = 0; j < yuv_.cols; j++) {
                cv::Vec3f &vec = yuv_.at<cv::Vec3f>(i, j);
                float yuv[3] = {vec[Y] * y, vec[U] * u, vec[V] * v};

                yuv2rgb(yuv, img.at<cv::Vec3b>(i, j).val);
            }
        }

        QImage image(img.data, img.cols, img.rows, img.step, QImage::Format_RGB888);
        return image.copy();
    }
private:
    cv::Mat yuv_;
};

class MainWindow {
public:
    MainWindow() {
        set_layout();
        set_interact();
    }

    void set_layout() {
        window_.setWindowTitle("YUV Display");
        window_.resize(600, 400);
        window_.setLayout(&main_layout_);

        lable_.setWindowTitle("This is Lable");
        chose_img_btn_.setText("chose image");

        yuv_group_.setTitle("yuv check");
        yuv_group_.setMaximumHeight(65);
        yuv_group_.setLayout(&yuv_layout_);
        y_box_.setText("Y");
        u_box_.setText("U");
        v_box_.setText("V");
        yuv_layout_.addWidget(&y_box_);
        yuv_layout_.addWidget(&u_box_);
        yuv_layout_.addWidget(&v_box_);

        convert_btn_.setText("convert");

        main_layout_.addWidget(&chose_img_btn_);
        main_layout_.addWidget(&lable_);
        main_layout_.addWidget(&yuv_group_);
        main_layout_.addWidget(&convert_btn_);

        window_.show();
    }

    void set_interact() {
        // 图片选择
        QObject::connect(&chose_img_btn_, &QPushButton::clicked, [&]() {
            QString filePath = QFileDialog::getOpenFileName(
                nullptr,
                "chose picture",
                "/mnt/c/Users/d0x13/Pictures",
                "图片文件 (*.png *.jpg *.jpeg *.bmp);;所有文件 (*.*)"
            );

            if (!filePath.isEmpty()) {
                // QMessageBox::information(nullptr, "你选择的文件", filePath);
                yuv_image_.read_image(filePath.toStdString());
                QImage qimg = yuv_image_.to_qimage();
                lable_.setPixmap(QPixmap::fromImage(qimg));
            }
        });

        // 通道选择
        QObject::connect(&convert_btn_, &QPushButton::clicked, [&]() {
            int y = static_cast<int>(y_box_.isChecked());
            int u = static_cast<int>(u_box_.isChecked());
            int v = static_cast<int>(v_box_.isChecked());
            spdlog::info("图片转换参数：{}, {}, {}", y, u, v);

            QImage qimg = yuv_image_.to_qimage(y, u, v);
            lable_.setPixmap(QPixmap::fromImage(qimg));
        });
    }

private:
    YuvImage yuv_image_;
    QWidget window_;

    QVBoxLayout main_layout_;
    QPushButton chose_img_btn_;
    QLabel lable_;

    QGroupBox yuv_group_;
    QHBoxLayout yuv_layout_;
    QCheckBox y_box_;
    QCheckBox u_box_;
    QCheckBox v_box_;

    QPushButton convert_btn_;
};



int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    MainWindow window;
    
    return app.exec();
}

