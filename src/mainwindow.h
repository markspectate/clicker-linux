#pragma once

#include <QMainWindow>

class QDoubleSpinBox;
class QLabel;

class InputReader;
class UinputDevice;
class Clicker;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(InputReader& reader,
               UinputDevice& uinput,
               Clicker& clicker,
               QWidget* parent = nullptr);

public slots:
    void updateStatus();
    void onCpsChanged();

private:
    InputReader& reader_;
    UinputDevice& uinput_;
    Clicker& clicker_;

    QDoubleSpinBox* minSpin_ = nullptr;
    QDoubleSpinBox* maxSpin_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};
