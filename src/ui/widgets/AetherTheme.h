#pragma once
#include <QColor>
#include <QString>

namespace AetherTheme {
inline const QColor background{"#08090B"};
inline const QColor sidebar{"#101216"};
inline const QColor surface{"#181B20"};
inline const QColor elevated{"#242830"};
inline const QColor primary{"#52C7FF"};
inline const QColor secondary{"#9B87F5"};
inline const QColor text{"#F3F7FA"};
inline const QColor muted{"#9CA5B1"};
inline const QColor border{"#303640"};
inline const QColor success{"#75C9A6"};
inline const QColor warning{"#DAB887"};
inline const QColor critical{"#E8818B"};
inline const QColor gpu{"#9B87F5"};
inline const QColor ram{"#AE99FF"};
inline const QColor upload{"#8E9AF5"};

inline QString styleSheet()
{
    return QStringLiteral(R"(
        QWidget { color: #F3F7FA; font-family: "Segoe UI"; font-size: 13px; }
        QWidget#central, QWidget#page, QWidget#cpuPage, QWidget#monitorPage, QWidget#pageContent,
        QStackedWidget#pages, QScrollArea, QScrollArea > QWidget > QWidget {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #101216,stop:1 #08090B);
        }
        QWidget#sidebar {
            background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #181B20,stop:1 #101216);
            border-right: 1px solid #303640;
        }
        QLabel#logo { color: #F3F7FA; font-size: 23px; font-weight: 700; letter-spacing: 2px; }
        QLabel#logoCaption { color: #9CA5B1; font-size: 10px; letter-spacing: 2px; }
        QLabel#pageTitle, QLabel#pageHeading, QLabel#cpuHeading { color: #F3F7FA; font-size: 27px; font-weight: 700; }
        QLabel#pageHint, QLabel#subtitle, QLabel#cpuSubtitle { color: #9CA5B1; font-size: 12px; }
        QLabel#sectionTitle, QLabel#cpuSection { color: #F3F7FA; font-size: 14px; font-weight: 600; }
        QFrame#sensorCard, QFrame#cpuCard, QFrame#metricCard {
            background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #20242B,stop:1 #181B20);
            border: 1px solid #303640; border-radius: 11px;
        }
        QLabel#sensorTitle, QLabel#cpuCaption, QLabel#metricTitle { color: #9CA5B1; font-size: 11px; border: none; }
        QLabel#sensorValue, QLabel#cpuValue, QLabel#metricValue {
            color: #F3F7FA; font-size: 24px; font-weight: 700; border: none;
        }
        QLabel#metricDetail { color: #9CA5B1; font-size: 11px; border: none; }
        QProgressBar { background: #242830; color: #F3F7FA; border: 1px solid #303640;
                       border-radius: 5px; text-align: center; min-height: 18px; }
        QProgressBar::chunk { background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #238BBF,stop:1 #52C7FF); border-radius: 4px; }
        QComboBox { background: #242830; color: #F3F7FA; border: 1px solid #303640;
                    border-radius: 7px; padding: 8px; min-height: 25px; }
        QComboBox QAbstractItemView { background: #242830; color: #F3F7FA; selection-background-color: #344957; }
        QCheckBox { color: #F3F7FA; spacing: 10px; }
        QToolButton#advancedToggle { color: #F3F7FA; background: #181B20;
            border: 1px solid #303640; border-radius: 8px; padding: 9px 13px;
            text-align: left; font-weight: 600; }
        QToolButton#advancedToggle:hover { border-color: #52C7FF; }
        QToolButton#metricInfo { color: #9CA5B1; background: #242830;
            border: 1px solid #3B4450; border-radius: 10px; font-size: 11px;
            font-weight: 700; }
        QToolButton#metricInfo:hover { color: #52C7FF; border-color: #52C7FF; }
        QToolButton#dashboardHelpButton { color: #52C7FF; background: #181B20;
            border: 1px solid #3B4450; border-radius: 17px; font-size: 17px;
            font-weight: 700; }
        QToolButton#dashboardHelpButton:hover { background: #242830; border-color: #52C7FF; }
        QDialog#dashboardHelpDialog { background: #101216; }
        QLabel#dashboardHelpTitle { color: #F3F7FA; font-size: 22px; font-weight: 700; }
        QFrame#dashboardHelpItem { background: #181B20; border: 1px solid #303640;
            border-radius: 9px; }
        QLabel#dashboardHelpItemTitle { color: #52C7FF; font-size: 13px;
            font-weight: 700; border: none; }
        QLabel#dashboardHelpItemBody { color: #C0C9D3; font-size: 12px; border: none; }
        QPushButton#dashboardHelpClose { background: #242830; color: #F3F7FA;
            border: 1px solid #3B4450; border-radius: 7px; padding: 8px 18px; }
        QPushButton#dashboardHelpClose:hover { border-color: #52C7FF; }
        QScrollBar:vertical { background: #08090B; width: 8px; }
        QScrollBar::handle:vertical { background: #3B4450; border-radius: 4px; min-height: 32px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
    )");
}
}
