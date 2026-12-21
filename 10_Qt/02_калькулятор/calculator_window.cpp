#include "calculator_window.h"

#include <QGridLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <cmath>

CalculatorWindow::CalculatorWindow(QWidget *parent) : QWidget(parent) {
    setWindowTitle("Калькулятор на Qt");
    setMinimumSize(300, 380);

    auto *root = new QVBoxLayout(this);

    display_ = new QLineEdit("0");
    display_->setReadOnly(true);
    display_->setAlignment(Qt::AlignRight);
    display_->setStyleSheet(
        "QLineEdit { font-size: 28px; padding: 8px; background: #1e1e2e; color: #cdd6f4; "
        "border: none; border-radius: 6px; }");
    root->addWidget(display_);

    auto *grid = new QGridLayout();
    grid->setSpacing(6);
    root->addLayout(grid);

    auto addButton = [&](const QString &text, int row, int col, int rowSpan = 1, int colSpan = 1) {
        auto *button = new QPushButton(text);
        button->setMinimumSize(56, 56);
        button->setStyleSheet("QPushButton { font-size: 20px; }");
        grid->addWidget(button, row, col, rowSpan, colSpan);
        return button;
    };

    // Ряд 1: очистка и деление
    QPushButton *clearButton = addButton("C", 1, 0, 1, 3);
    QPushButton *divideButton = addButton("÷", 1, 3);

    // Ряды 2-4: цифры и арифметика
    const char *layout[4][4] = {
        {"7", "8", "9", "×"},
        {"4", "5", "6", "-"},
        {"1", "2", "3", "+"},
        {"0", ".", "=", ""},
    };

    QPushButton *zeroButton = nullptr;
    QPushButton *dotButton = nullptr;
    QPushButton *equalsButton = nullptr;
    QPushButton *operatorButtons[3] = {nullptr, nullptr, nullptr};

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            const QString text = QString::fromUtf8(layout[r][c]);
            if (text.isEmpty()) {
                continue;
            }
            const int row = r + 2;
            if (text == "0") {
                zeroButton = addButton(text, row, 0, 1, 2);
            } else {
                QPushButton *button = addButton(text, row, c);
                if (text == ".") {
                    dotButton = button;
                } else if (text == "=") {
                    equalsButton = button;
                } else if (text == "×" || text == "-" || text == "+") {
                    // Индекс совпадает с порядком столбцов: × = 0, - = 1, + = 2
                    const int opIndex = (text == "×") ? 0 : (text == "-" ? 1 : 2);
                    operatorButtons[opIndex] = button;
                }
            }
        }
    }

    // Подключаем сигналы к слотам. this — получатель, &CalculatorWindow::... — слот.
    connect(clearButton, &QPushButton::clicked, this, &CalculatorWindow::onClearClicked);
    connect(divideButton, &QPushButton::clicked, this, &CalculatorWindow::onOperatorClicked);
    connect(equalsButton, &QPushButton::clicked, this, &CalculatorWindow::onEqualsClicked);

    for (const char *digit : {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "."}) {
        QPushButton *button = nullptr;
        const QString text = QString::fromUtf8(digit);
        if (text == "0") {
            button = zeroButton;
        } else if (text == ".") {
            button = dotButton;
        } else {
            // Ищем кнопку по тексту среди всех потомков-кнопок.
            for (QPushButton *candidate : findChildren<QPushButton *>()) {
                if (candidate->text() == text) {
                    button = candidate;
                    break;
                }
            }
        }
        if (button) {
            connect(button, &QPushButton::clicked, this, &CalculatorWindow::onDigitClicked);
        }
    }

    for (QPushButton *button : operatorButtons) {
        if (button) {
            connect(button, &QPushButton::clicked, this, &CalculatorWindow::onOperatorClicked);
        }
    }
}

void CalculatorWindow::onDigitClicked() {
    // sender() возвращает объект, который испустил сигнал.
    auto *button = qobject_cast<QPushButton *>(sender());
    if (!button) {
        return;
    }

    const QString digit = button->text();

    if (display_->text() == "Ошибка") {
        display_->setText("0");
        startNewNumber_ = true;
    }

    if (startNewNumber_) {
        display_->setText(digit == "." ? "0." : digit);
        startNewNumber_ = false;
        return;
    }

    QString current = display_->text();
    if (digit == "." && current.contains('.')) {
        return;
    }
    if (current == "0" && digit != ".") {
        current = digit;
    } else {
        current += digit;
    }
    display_->setText(current);
}

void CalculatorWindow::onOperatorClicked() {
    auto *button = qobject_cast<QPushButton *>(sender());
    if (!button) {
        return;
    }

    const QString op = button->text();
    double value = display_->text().toDouble();

    if (!pendingOperator_.isEmpty() && !startNewNumber_) {
        double result = 0.0;
        if (!applyOperator(accumulator_, pendingOperator_, value, result)) {
            showError();
            return;
        }
        accumulator_ = result;
        display_->setText(QString::number(result, 'g', 12));
    } else {
        accumulator_ = value;
    }

    pendingOperator_ = op;
    startNewNumber_ = true;
}

void CalculatorWindow::onEqualsClicked() {
    if (pendingOperator_.isEmpty()) {
        return;
    }

    double value = display_->text().toDouble();
    double result = 0.0;
    if (!applyOperator(accumulator_, pendingOperator_, value, result)) {
        showError();
        return;
    }

    display_->setText(QString::number(result, 'g', 12));
    accumulator_ = result;
    pendingOperator_.clear();
    startNewNumber_ = true;
}

void CalculatorWindow::onClearClicked() {
    display_->setText("0");
    accumulator_ = 0.0;
    pendingOperator_.clear();
    startNewNumber_ = true;
}

bool CalculatorWindow::applyOperator(double left, const QString &op, double right,
                                     double &result) const {
    if (op == "+") {
        result = left + right;
    } else if (op == "-") {
        result = left - right;
    } else if (op == "×") {
        result = left * right;
    } else if (op == "÷") {
        if (std::abs(right) < 1e-15) {
            return false;  // деление на ноль
        }
        result = left / right;
    } else {
        return false;
    }
    return std::isfinite(result);
}

void CalculatorWindow::showError() {
    display_->setText("Ошибка");
    accumulator_ = 0.0;
    pendingOperator_.clear();
    startNewNumber_ = true;
}
