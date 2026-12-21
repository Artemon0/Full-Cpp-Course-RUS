/*
 * ============================================================================
 * Урок 10.1: Hello, Qt!
 * Тема: Минимальное окно, сигналы и слоты, лямбды
 * ============================================================================
 *
 * Что демонстрируется:
 *   - QApplication — цикл событий приложения (аналог main + message loop)
 *   - QWidget, QVBoxLayout, QLabel, QLineEdit, QPushButton
 *   - QObject::connect с лямбдой (сигнал clicked -> наша функция)
 *   - connect от QLineEdit::returnPressed (нажатие Enter)
 *
 * Сборка: см. 10_Qt/CMakeLists.txt (нужен Qt6 Widgets)
 * ============================================================================
 */

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

// Небольшая помощница для автотестов: если задана переменная окружения
// CPP_COURSE_AUTOCLOSE_MS, окно закроется само через указанное число мс.
static void scheduleAutoClose() {
    bool ok = false;
    int ms = qEnvironmentVariableIntValue("CPP_COURSE_AUTOCLOSE_MS", &ok);
    if (ok && ms > 0) {
        QTimer::singleShot(ms, &QApplication::quit);
    }
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("HelloQt");
    QApplication::setApplicationVersion("2.0");

    // Главное окно. Родитель (nullptr) не нужен — окно верхнего уровня.
    QWidget window;
    window.setWindowTitle("Урок 1: Hello, Qt!");
    window.resize(420, 260);

    // Вертикальная компоновка сама расставляет виджеты и меняет размеры.
    auto *layout = new QVBoxLayout(&window);

    auto *title = new QLabel("<h2>Привет, Qt! 👋</h2>");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto *nameEdit = new QLineEdit();
    nameEdit->setPlaceholderText("Введите имя и нажмите Enter...");
    nameEdit->setClearButtonEnabled(true);

    // Горизонтальная строка: поле ввода + кнопка.
    auto *row = new QHBoxLayout();
    row->addWidget(nameEdit);

    auto *helloButton = new QPushButton("Поздороваться");
    helloButton->setDefault(true);  // кнопка по умолчанию (реагирует на Enter)
    row->addWidget(helloButton);
    layout->addLayout(row);

    auto *greetingLabel = new QLabel("Здесь появится приветствие.");
    greetingLabel->setAlignment(Qt::AlignCenter);
    greetingLabel->setStyleSheet("QLabel { font-size: 14px; padding: 8px; }");
    layout->addWidget(greetingLabel);

    auto *counterLabel = new QLabel("Кнопка нажата: 0 раз");
    counterLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(counterLabel);

    // Счётчик нажатий. Захватываем по ссылке [&], потому что переменные
    // живут в main() и переживут окно.
    int clicks = 0;

    // Лямбда-слот: обычная функция, которую Qt вызовет при сигнале.
    auto greet = [&]() {
        QString name = nameEdit->text().trimmed();
        if (name.isEmpty()) {
            greetingLabel->setText("Сначала введите имя 🙂");
        } else {
            greetingLabel->setText(QString("Привет, <b>%1</b>!").arg(name.toHtmlEscaped()));
        }

        ++clicks;
        counterLabel->setText(QString("Кнопка нажата: %1 раз").arg(clicks));
    };

    // Сигнал clicked -> лямбда greet.
    QObject::connect(helloButton, &QPushButton::clicked, &window, greet);
    // Сигнал returnPressed (Enter в QLineEdit) -> та же лямбда.
    QObject::connect(nameEdit, &QLineEdit::returnPressed, &window, greet);

    scheduleAutoClose();
    window.show();

    // Передаём управление Qt: дальше код работает по событиям.
    return app.exec();
}

/*
 * Попробуйте сами:
 *  1. Добавьте QCheckBox «Официальное приветствие» и меняйте текст приветствия.
 *  2. Добавьте кнопку «Сброс», обнуляющую счётчик.
 *  3. Замените лямбду на отдельный слот в классе с Q_OBJECT (см. урок 2).
 */
