#include "mainwindow.h"
#include "inputreader.h"
#include "uinputdevice.h"
#include "clicker.h"

#include <QWidget>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QDoubleSpinBox>
#include <QLabel>

MainWindow::MainWindow(InputReader& reader,
                       UinputDevice& uinput,
                       Clicker& clicker,
                       QWidget* parent)
    : QMainWindow(parent), reader_(reader), uinput_(uinput), clicker_(clicker) {
    (void)uinput_;
    setWindowTitle("Clicker Linux - Pot PvP");

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);

    auto* cpsGroup = new QGroupBox("Rango de CPS", this);
    auto* form = new QFormLayout(cpsGroup);

    minSpin_ = new QDoubleSpinBox(this);
    minSpin_->setRange(1.0, 50.0);
    minSpin_->setDecimals(1);
    minSpin_->setSingleStep(0.5);
    minSpin_->setValue(14.0);
    minSpin_->setSuffix(" cps");

    maxSpin_ = new QDoubleSpinBox(this);
    maxSpin_->setRange(1.0, 50.0);
    maxSpin_->setDecimals(1);
    maxSpin_->setSingleStep(0.5);
    maxSpin_->setValue(19.0);
    maxSpin_->setSuffix(" cps");

    form->addRow("Mínimo:", minSpin_);
    form->addRow("Máximo:", maxSpin_);
    layout->addWidget(cpsGroup);

    statusLabel_ = new QLabel(this);
    statusLabel_->setAlignment(Qt::AlignCenter);
    statusLabel_->setStyleSheet("font-size: 14pt; font-weight: bold; padding: 8px;");
    layout->addWidget(statusLabel_);

    auto* info = new QLabel(
        "Tecla de toggle: <b>B</b><br>"
        "Modo: <b>HOLD</b> (clickea solo mientras mantengas el click izquierdo)<br>"
        "Solo afecta al click izquierdo. Soltar = corte instantáneo.",
        this);
    info->setWordWrap(true);
    layout->addWidget(info);

    layout->addStretch();
    setCentralWidget(central);
    resize(380, 240);

    connect(minSpin_, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onCpsChanged);
    connect(maxSpin_, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onCpsChanged);

    onCpsChanged();
    updateStatus();
}

void MainWindow::onCpsChanged() {
    double mn = minSpin_->value();
    double mx = maxSpin_->value();
    if (mx < mn) {
        maxSpin_->blockSignals(true);
        maxSpin_->setValue(mn);
        maxSpin_->blockSignals(false);
        mx = mn;
    }
    clicker_.setCpsRange(mn, mx);
}

void MainWindow::updateStatus() {
    if (reader_.isToggleActive()) {
        statusLabel_->setText("ACTIVO  (B para apagar)");
        statusLabel_->setStyleSheet(
            "font-size: 14pt; font-weight: bold; padding: 8px; color: white;"
            "background-color: #2ecc71; border-radius: 6px;");
    } else {
        statusLabel_->setText("APAGADO  (B para activar)");
        statusLabel_->setStyleSheet(
            "font-size: 14pt; font-weight: bold; padding: 8px; color: white;"
            "background-color: #e74c3c; border-radius: 6px;");
    }
}
