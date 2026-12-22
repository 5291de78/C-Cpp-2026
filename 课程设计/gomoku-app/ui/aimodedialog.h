#pragma once

#include <QDialog>

// 开启 AI 托管对话框：选择 本地程序插件 / 大模型。
class AiModeDialog : public QDialog {
    Q_OBJECT
public:
    enum Mode { Local = 1, Llm = 2 };
    explicit AiModeDialog(QWidget* parent = nullptr);
    int selectedMode() const { return mode_; }

private:
    int mode_ = Local;
};
