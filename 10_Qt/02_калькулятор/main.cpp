#include "calculator_window.h"

#include <QApplication>
#include <QTimer>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("QtCalculator");

    CalculatorWindow window;
    window.show();

    bool ok = false;
    int ms = qEnvironmentVariableIntValue("CPP_COURSE_AUTOCLOSE_MS", &ok);
    if (ok && ms > 0) {
        QTimer::singleShot(ms, &QApplication::quit);
    }

    return app.exec();
}
