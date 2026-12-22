#pragma once

#include <QDialog>

class QRadioButton;

// 人机对战设置对话框：本方执棋 + 难度。
class LocalSetupDialog : public QDialog {
    Q_OBJECT
public:
    explicit LocalSetupDialog(QWidget* parent = nullptr);

    int humanColor() const;            // 1=黑 2=白
    QString effort() const;            // low / medium / high

private:
    QRadioButton* blackRadio_;
    QRadioButton* whiteRadio_;
    QRadioButton* easyRadio_;
    QRadioButton* midRadio_;
    QRadioButton* hardRadio_;
};
