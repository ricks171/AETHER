#pragma once
#include <QWidget>
class QLabel;
class QComboBox;
class QCheckBox;

class SettingsPage : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsPage(QWidget* parent = nullptr);
signals:
    void preferencesChanged(int milliseconds, bool showGraphs,
                            bool reducedMotion, bool compactSidebar);
    void descriptionsChanged(bool visible);
    void languageChanged(const QString& language);
private:
    void savePreferences();
    void setWindowsStartup(bool enabled);
    QComboBox* interval = nullptr;
    QComboBox* language = nullptr;
    QCheckBox* graphs = nullptr;
    QCheckBox* descriptions = nullptr;
    QCheckBox* reducedMotion = nullptr;
    QCheckBox* compactSidebar = nullptr;
    QCheckBox* startup = nullptr;
    QLabel* status = nullptr;
};
