#pragma once

#include "../ai/llmplayer.h"

#include <QDialog>
#include <QList>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QNetworkAccessManager;
class QRadioButton;

// 大模型设置对话框：配置方案保存在本地（QSettings）。
class LlmSettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit LlmSettingsDialog(QWidget* parent = nullptr);

    // 读取当前选中的方案；没有配置时返回带默认值/空值的方案。
    static LlmPlayer::Config currentConfig();
    static QList<LlmPlayer::Config> loadProfiles();
    static void saveProfiles(const QList<LlmPlayer::Config>& profiles, int current);

private:
    void loadIntoForm(const LlmPlayer::Config& cfg);
    LlmPlayer::Config formToConfig() const;
    void fetchModels(bool testOnly);

    QComboBox* profileCombo_;
    QLineEdit* baseUrlEdit_;
    QLineEdit* apiKeyEdit_;
    QComboBox* modelCombo_;
    QCheckBox* deepThinkCheck_;
    QRadioButton* effortLow_;
    QRadioButton* effortMid_;
    QRadioButton* effortHigh_;
    QNetworkAccessManager* nam_;
    QList<LlmPlayer::Config> profiles_;
    bool loading_ = false;
};
