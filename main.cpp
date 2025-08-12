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
#include <QMetaObject>
#include <QObject>
#include <QCoreApplication>

#include <string>
#include <opencv2/opencv.hpp>
#include <spdlog/spdlog.h>
#include <thread>
#include <filesystem>
#include <future>

bool is_video_file(const std::string &file_path);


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

class MainWindow : public QObject{
    Q_OBJECT
public:
    MainWindow() {
        set_layout();
        set_interact();
    }

signals:
    void frameReady(const QImage &frame);

private:
    void set_layout() {
        window_.setWindowTitle("YUV Display");
        window_.resize(600, 400);
        window_.setLayout(&main_layout_);

        lable_.setWindowTitle("This is Lable");
        lable_.setFixedSize(580, 350);
        lable_.setScaledContents(true);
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
        QObject::connect(this, &MainWindow::frameReady, this, [&](const QImage &qimg){
            lable_.setPixmap(QPixmap::fromImage(qimg));
        });

        // 图片选择
        QObject::connect(&chose_img_btn_, &QPushButton::clicked, [&]() {
            QString filePath = QFileDialog::getOpenFileName(
                nullptr,
                "chose picture",
                "/mnt/c/Users/admin/Videos",
                "视频文件 (*.mp4);;图片文件 (*.png *.jpg *.jpeg *.bmp);;所有文件 (*.*);;"
            );

            if (!filePath.isEmpty()) {
                if (is_video_file(filePath.toStdString())) {
                    // (void)std::async(std::launch::async, &MainWindow::video_play, this, filePath.toStdString());
                    th_play = std::thread(&MainWindow::video_play, this, filePath.toStdString());
                    th_play.detach();
                    spdlog::info("{} 视频播放线程已创建", filePath.toStdString());
                } else {
                    // QMessageBox::information(nullptr, "你选择的文件", filePath);
                    yuv_image_.read_image(filePath.toStdString());
                    QImage qimg = yuv_image_.to_qimage();
                    lable_.setPixmap(QPixmap::fromImage(qimg));
                }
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

    void video_play(const std::string &video_path) {
        spdlog::info("播放视频: {}", video_path);
        cv::VideoCapture cap(video_path);
        cv::Mat frame;

        while (cap.read(frame)) {
            QImage qimg(frame.data, frame.cols, frame.rows, frame.step, QImage::Format_BGR888);
            // lable_.setPixmap(QPixmap::fromImage(qimg));
            emit this->frameReady(qimg);
            std::this_thread::sleep_for(std::chrono::milliseconds(35));
        }

        spdlog::info("{} 播放结束", video_path);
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

    std::thread th_play;
};



int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    MainWindow window;
    
    return app.exec();
}

bool is_video_file(const std::string &file_path)
{
    std::filesystem::path file = file_path;
    return file.extension().string() == ".mp4";
}


#include "main.moc"