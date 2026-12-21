/*
 * ============================================================================
 * Урок 10.2: Калькулятор на Qt
 * Тема: Q_OBJECT, собственные слоты, QGridLayout, sender()
 * ============================================================================
 */

#pragma once

#include <QString>
#include <QWidget>

class QLineEdit;

// Класс окна. Q_OBJECT включает мета-объектную систему Qt:
// без него не будут работать собственные сигналы/слоты и qobject_cast.
class CalculatorWindow : public QWidget {
    Q_OBJECT

public:
    explicit CalculatorWindow(QWidget *parent = nullptr);

private slots:
    // Слоты — обычные функции, которые Qt вызывает по сигналу.
    void onDigitClicked();
    void onOperatorClicked();
    void onEqualsClicked();
    void onClearClicked();

private:
    bool applyOperator(double left, const QString &op, double right, double &result) const;
    void showError();

    QLineEdit *display_ = nullptr;
    double accumulator_ = 0.0;
    QString pendingOperator_;
    bool startNewNumber_ = true;
};
