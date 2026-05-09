#include <QApplication>
#include <QMessageBox>
#include <QMetaObject>

#include "mainwindow.h"
#include "inputreader.h"
#include "uinputdevice.h"
#include "clicker.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setApplicationName("clicker-linux");

    UinputDevice uinput;
    if (!uinput.open()) {
        QMessageBox::critical(nullptr, "Error",
            "No se pudo abrir /dev/uinput.\n\n"
            "Soluciones:\n"
            "  1) sudo chmod 660 /dev/uinput && sudo chown root:input /dev/uinput\n"
            "  2) Instalar la regla udev incluida (99-uinput-clicker.rules) en\n"
            "     /etc/udev/rules.d/ y reiniciar.\n"
            "  3) Asegurarse de pertenecer al grupo 'input'.");
        return 1;
    }

    InputReader reader;
    if (!reader.start()) {
        QMessageBox::critical(nullptr, "Error",
            "No se pudo abrir ningún dispositivo en /dev/input/event*.\n\n"
            "Agrega tu usuario al grupo 'input':\n"
            "  sudo usermod -aG input $USER\n"
            "Luego cierra sesión y vuelve a iniciarla.");
        return 1;
    }

    Clicker clicker(reader, uinput);
    clicker.start();

    MainWindow w(reader, uinput, clicker);

    // Wire reader -> (clicker wake + GUI update). The callback runs on the
    // reader thread, so we marshal GUI updates via QueuedConnection.
    reader.onStateChange = [&clicker, &w]() {
        clicker.notifyStateChange();
        QMetaObject::invokeMethod(&w, "updateStatus", Qt::QueuedConnection);
    };

    w.show();
    int rc = app.exec();

    clicker.stop();
    reader.stop();
    return rc;
}
