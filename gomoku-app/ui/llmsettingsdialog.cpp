#include "llmsettingsdialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QVBoxLayout>

static LlmPlayer::Config fromJson(const QJsonObject& o) {
    LlmPlayer::Config c;
    c.baseUrl = o[QStringLiteral("baseUrl")].toString();
    c.apiKey = o[QStringLiteral("apiKey")].toString();
    c.model = o[QStringLiteral("model")].toString();
    c.deepThink = o[QStringLiteral("deepThink")].toBool();
    c.effort = o[QStringLiteral("effort")].toString(QStringLiteral("medium"));
    return c;
}

static QJsonObject toJson(const LlmPlayer::Config& c) {
    return {{QStringLiteral("baseUrl"), c.baseUrl},
            {QStringLiteral("apiKey"), c.apiKey},
            {QStringLiteral("model"), c.model},
            {QStringLiteral("deepThink"), c.deepThink},
            {QStringLiteral("effort"), c.effort}};
}

QList<LlmPlayer::Config> LlmSettingsDialog::loadProfiles() {
    QSettings st;
    const QJsonDocument doc = QJsonDocument::fromJson(
        st.value(QStringLiteral("llm/profiles")).toByteArray());
    QList<LlmPlayer::Config> out;
    for (const auto& v : doc.array()) out.append(fromJson(v.toObject()));
    return out;
}

void LlmSettingsDialog::saveProfiles(const QList<LlmPlayer::Config>& profiles, int current) {
    QJsonArray arr;
    for (const auto& c : profiles) arr.append(toJson(c));
    QSettings st;
    st.setValue(QStringLiteral("llm/profiles"),
                QJsonDocument(arr).toJson(QJsonDocument::Compact));
    st.setValue(QStringLiteral("llm/current"), current);
}

LlmPlayer::Config LlmSettingsDialog::currentConfig() {
    const auto profiles = loadProfiles();
    QSettings st;
    const int cur = st.value(QStringLiteral("llm/current"), 0).toInt();
    if (cur >= 0 && cur < profiles.size()) return profiles[cur];
    return {};
}

LlmSettingsDialog::LlmSettingsDialog(QWidget* parent)
    : QDialog(parent), nam_(new QNetworkAccessManager(this)) {
    setWindowTitle(QStringLiteral("AI 设置"));
    setMinimumWidth(520);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("大模型设置"));
    title->setStyleSheet(QStringLiteral("font-size:16px; font-weight:bold;"));
    root->addWidget(title);

    auto* form = new QFormLayout;
    form->setSpacing(12);

    auto* profileRow = new QHBoxLayout;
    profileCombo_ = new QComboBox;
    auto* newBtn = new QPushButton(QStringLiteral("新建"));
    profileRow->addWidget(profileCombo_, 1);
    profileRow->addWidget(newBtn);
    form->addRow(QStringLiteral("配置方案"), profileRow);

    baseUrlEdit_ = new QLineEdit;
    baseUrlEdit_->setPlaceholderText(QStringLiteral("https://api.openai.com/v1"));
    form->addRow(QStringLiteral("Base URL"), baseUrlEdit_);

    auto* keyRow = new QHBoxLayout;
    apiKeyEdit_ = new QLineEdit;
    apiKeyEdit_->setEchoMode(QLineEdit::Password);
    auto* eyeBtn = new QPushButton(QStringLiteral("👁"));
    eyeBtn->setFixedWidth(40);
    eyeBtn->setCheckable(true);
    keyRow->addWidget(apiKeyEdit_, 1);
    keyRow->addWidget(eyeBtn);
    form->addRow(QStringLiteral("API Key"), keyRow);
    connect(eyeBtn, &QPushButton::toggled, this, [this](bool on) {
        apiKeyEdit_->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
    });

    auto* modelRow = new QHBoxLayout;
    modelCombo_ = new QComboBox;
    modelCombo_->setEditable(true);
    auto* fetchBtn = new QPushButton(QStringLiteral("↻"));
    fetchBtn->setFixedWidth(40);
    fetchBtn->setToolTip(QStringLiteral("从接口拉取模型列表"));
    modelRow->addWidget(modelCombo_, 1);
    modelRow->addWidget(fetchBtn);
    form->addRow(QStringLiteral("模型名称"), modelRow);

    deepThinkCheck_ = new QCheckBox(QStringLiteral("启用后按下方级别附加 reasoning_effort"));
    form->addRow(QStringLiteral("深度思考"), deepThinkCheck_);

    auto* effortRow = new QHBoxLayout;
    effortLow_ = new QRadioButton(QStringLiteral("低"));
    effortMid_ = new QRadioButton(QStringLiteral("中"));
    effortHigh_ = new QRadioButton(QStringLiteral("高"));
    effortMid_->setChecked(true);
    effortRow->addWidget(effortLow_);
    effortRow->addWidget(effortMid_);
    effortRow->addWidget(effortHigh_);
    effortRow->addStretch();
    form->addRow(QStringLiteral("思考级别"), effortRow);

    root->addLayout(form);
    root->addStretch();

    auto* btns = new QHBoxLayout;
    auto* testBtn = new QPushButton(QStringLiteral("测试连接"));
    testBtn->setFlat(true);
    testBtn->setStyleSheet(QStringLiteral("color:#1976D2;"));
    btns->addWidget(testBtn);
    btns->addStretch();
    auto* cancelBtn = new QPushButton(QStringLiteral("取消"));
    auto* saveBtn = new QPushButton(QStringLiteral("保存"));
    saveBtn->setObjectName(QStringLiteral("primary"));
    btns->addWidget(cancelBtn);
    btns->addWidget(saveBtn);
    root->addLayout(btns);

    // 载入方案
    profiles_ = loadProfiles();
    if (profiles_.isEmpty()) {
        LlmPlayer::Config def;
        def.model = QStringLiteral("gpt-4o-mini");
        profiles_.append(def);
    }
    for (int i = 0; i < profiles_.size(); ++i)
        profileCombo_->addItem(QStringLiteral("方案 %1").arg(i + 1));
    QSettings st;
    const int cur = qBound(0, st.value(QStringLiteral("llm/current"), 0).toInt(),
                           int(profiles_.size()) - 1);
    profileCombo_->setCurrentIndex(cur);
    loadIntoForm(profiles_[cur]);

    connect(profileCombo_, &QComboBox::currentIndexChanged, this, [this](int idx) {
        if (loading_ || idx < 0 || idx >= profiles_.size()) return;
        profiles_[profileCombo_->property("prev").toInt()] = formToConfig();
        profileCombo_->setProperty("prev", idx);
        loadIntoForm(profiles_[idx]);
    });
    profileCombo_->setProperty("prev", cur);

    connect(newBtn, &QPushButton::clicked, this, [this]() {
        profiles_[profileCombo_->currentIndex()] = formToConfig();
        LlmPlayer::Config def;
        profiles_.append(def);
        profileCombo_->addItem(QStringLiteral("方案 %1").arg(profiles_.size()));
        profileCombo_->setCurrentIndex(int(profiles_.size()) - 1);
    });

    connect(fetchBtn, &QPushButton::clicked, this, [this]() { fetchModels(false); });
    connect(testBtn, &QPushButton::clicked, this, [this]() { fetchModels(true); });
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveBtn, &QPushButton::clicked, this, [this]() {
        profiles_[profileCombo_->currentIndex()] = formToConfig();
        saveProfiles(profiles_, profileCombo_->currentIndex());
        accept();
    });
}

void LlmSettingsDialog::loadIntoForm(const LlmPlayer::Config& cfg) {
    loading_ = true;
    baseUrlEdit_->setText(cfg.baseUrl);
    apiKeyEdit_->setText(cfg.apiKey);
    modelCombo_->setCurrentText(cfg.model);
    deepThinkCheck_->setChecked(cfg.deepThink);
    effortLow_->setChecked(cfg.effort == QLatin1String("low"));
    effortMid_->setChecked(cfg.effort != QLatin1String("low") &&
                           cfg.effort != QLatin1String("high"));
    effortHigh_->setChecked(cfg.effort == QLatin1String("high"));
    loading_ = false;
}

LlmPlayer::Config LlmSettingsDialog::formToConfig() const {
    LlmPlayer::Config c;
    c.baseUrl = baseUrlEdit_->text().trimmed();
    c.apiKey = apiKeyEdit_->text().trimmed();
    c.model = modelCombo_->currentText().trimmed();
    c.deepThink = deepThinkCheck_->isChecked();
    c.effort = effortLow_->isChecked() ? QStringLiteral("low")
             : effortHigh_->isChecked() ? QStringLiteral("high")
                                        : QStringLiteral("medium");
    return c;
}

void LlmSettingsDialog::fetchModels(bool testOnly) {
    QString base = baseUrlEdit_->text().trimmed();
    while (base.endsWith(QLatin1Char('/'))) base.chop(1);
    if (base.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请先填写 Base URL"));
        return;
    }
    QNetworkRequest req(QUrl(base + QStringLiteral("/models")));
    req.setRawHeader("Authorization", "Bearer " + apiKeyEdit_->text().trimmed().toUtf8());
    QNetworkReply* reply = nam_->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, testOnly]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            QMessageBox::warning(this, QStringLiteral("连接失败"),
                                 QStringLiteral("请求失败：%1").arg(reply->errorString()));
            return;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QStringList models;
        for (const auto& v : doc[QStringLiteral("data")].toArray())
            models << v.toObject()[QStringLiteral("id")].toString();
        if (testOnly) {
            QMessageBox::information(this, QStringLiteral("连接成功"),
                                     QStringLiteral("连接成功，共 %1 个模型可用。")
                                         .arg(models.size()));
        } else {
            const QString cur = modelCombo_->currentText();
            modelCombo_->clear();
            modelCombo_->addItems(models);
            modelCombo_->setCurrentText(cur);
        }
    });
}
