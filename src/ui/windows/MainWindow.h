#pragma once

#include <QMainWindow>
class AetherSidebar;
class QResizeEvent;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget* parent = nullptr);
protected:
    void resizeEvent(QResizeEvent* event) override;
private:
    void buildUi(int selectedPage);
    AetherSidebar* sidebar_ = nullptr;
    bool compactPreference_ = false;
};
