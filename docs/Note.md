# 布局方式

![layout](./res/layout.png)

### Demo

```cpp
#include <QApplication>
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QTextEdit>
#include <QCheckBox>
#include <QRadioButton>
#include <QComboBox>
#include <QSlider>
#include <QProgressBar>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QFont font("Noto Sans CJK SC", 10);
    app.setFont(font);

    QWidget window;
    window.setWindowTitle("Qt5 Demo");
    window.resize(400, 600);

    // 创建控件
    QLabel *label = new QLabel("请输入你的名字：");

    QLineEdit *lineEdit = new QLineEdit;

    QPushButton *greetButton = new QPushButton("打招呼");

    QTextEdit *textEdit = new QTextEdit;
    textEdit->setPlaceholderText("这里是多行文本框");

    QCheckBox *checkBox = new QCheckBox("我同意条款");

    QRadioButton *radio1 = new QRadioButton("选项 1");
    QRadioButton *radio2 = new QRadioButton("选项 2");
    radio1->setChecked(true);

    QComboBox *comboBox = new QComboBox;
    comboBox->addItems({"选项A", "选项B", "选项C"});

    QSlider *slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, 100);
    slider->setValue(50);

    QProgressBar *progressBar = new QProgressBar;
    progressBar->setRange(0, 100);
    progressBar->setValue(50);

    // 布局 - 单选按钮放进一个组盒子
    QGroupBox *radioGroup = new QGroupBox("单选按钮");
    QHBoxLayout *radioLayout = new QHBoxLayout;
    radioLayout->addWidget(radio1);
    radioLayout->addWidget(radio2);
    radioGroup->setLayout(radioLayout);

    // 复选
    QCheckBox *check1 = new QCheckBox("选项 A");
    QCheckBox *check2 = new QCheckBox("选项 B");
    QCheckBox *check3 = new QCheckBox("选项 C");
    QHBoxLayout *layout = new QHBoxLayout;
    layout->addWidget(check1);
    layout->addWidget(check2);
    layout->addWidget(check3);
    QGroupBox *checkGroup = new QGroupBox("单选按钮");
    checkGroup->setLayout(layout);



    // 主布局
    QVBoxLayout *mainLayout = new QVBoxLayout(&window);
    mainLayout->addWidget(label);
    mainLayout->addWidget(lineEdit);
    mainLayout->addWidget(greetButton);
    mainLayout->addWidget(textEdit);
    mainLayout->addWidget(checkBox);
    mainLayout->addWidget(radioGroup);
    mainLayout->addWidget(checkGroup);
    mainLayout->addWidget(comboBox);
    mainLayout->addWidget(slider);
    mainLayout->addWidget(progressBar);

    // 按钮点击事件
    QObject::connect(greetButton, &QPushButton::clicked, [&]() {
        if (!checkBox->isChecked()) {
            QMessageBox::warning(&window, "警告", "请先同意条款！");
            return;
        }
        QString name = lineEdit->text().trimmed();
        if (name.isEmpty()) {
            QMessageBox::warning(&window, "警告", "名字不能为空！");
            return;
        }
        QString option = radio1->isChecked() ? "选项 1" : "选项 2";
        QString combo = comboBox->currentText();

        QString msg = QString("你好，%1！\n你选择了：%2，组合框选项是：%3\n滑动条值：%4")
                      .arg(name)
                      .arg(option)
                      .arg(combo)
                      .arg(slider->value());
        QMessageBox::information(&window, "Hello", msg);
    });

    // 滑动条改变时同步更新进度条
    QObject::connect(slider, &QSlider::valueChanged, progressBar, &QProgressBar::setValue);

    window.show();
    return app.exec();
}

```