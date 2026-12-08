#include "mainwindow.h"
#include "selftest.h"

#include <QApplication>
#include <QCoreApplication>
#include <QTimer>

static const char* kStyle = R"(
QWidget { font-family: "Microsoft YaHei", "PingFang SC", sans-serif; color: #202124; font-size: 13px; }
QMainWindow, QStackedWidget, QWidget#page { background: #F5F5F5; }
QFrame#card { background: #FFFFFF; border: 1px solid #E5E5E5; border-radius: 10px; }
QFrame#card[selected="true"] { border: 2px solid #1976D2; }
QPushButton { background: #FFFFFF; border: 1px solid #DADCE0; border-radius: 6px; padding: 8px 18px; }
QPushButton:hover { background: #F1F3F4; }
QPushButton:disabled { color: #9AA0A6; background: #F1F3F4; }
QPushButton#primary { background: #1976D2; color: #FFFFFF; border: none; }
QPushButton#primary:hover { background: #1565C0; }
QPushButton#danger { color: #D93025; border: 1px solid #D93025; background: #FFFFFF; }
QPushButton#danger:hover { background: #FCE8E6; }
QLineEdit, QComboBox { background: #FFFFFF; border: 1px solid #DADCE0; border-radius: 6px; padding: 6px 10px; }
QLineEdit:focus, QComboBox:focus { border-color: #1976D2; }
QLabel#h1 { font-size: 20px; font-weight: bold; }
QLabel#sub { color: #5F6368; }
QLabel#tag { background: #F1F3F4; color: #5F6368; border-radius: 4px; padding: 2px 8px; }
QLabel#tagAI { background: #E8F0FE; color: #1976D2; border-radius: 4px; padding: 2px 8px; }
QTabWidget::pane { border: none; }
QTabBar::tab { padding: 8px 18px; color: #5F6368; }
QTabBar::tab:selected { color: #202124; background: #FFFFFF; border-radius: 6px; }
QListWidget { background: #FFFFFF; border: 1px solid #E5E5E5; border-radius: 8px; }
QCheckBox { spacing: 6px; }
QToolTip { color: #202124; background: #FFFFFF; border: 1px solid #DADCE0; }
)";

int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        if (qstrcmp(argv[i], "--selftest") == 0) {
            QCoreApplication app(argc, argv);
            SelfTest test;
            QTimer::singleShot(0, &test, &SelfTest::start);
            return app.exec();
        }
    }

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("gomoku"));
    app.setOrganizationName(QStringLiteral("gomoku"));
    app.setStyleSheet(QString::fromUtf8(kStyle));

    MainWindow w;
    w.show();
    return app.exec();
}
