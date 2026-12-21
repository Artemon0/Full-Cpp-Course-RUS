#include "notes_window.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QStatusBar>
#include <QTextEdit>

NotesWindow::NotesWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Заметки — Qt");
    resize(760, 520);

    editor_ = new QTextEdit(this);
    editor_->setPlaceholderText("Пишите здесь свои заметки...");
    setCentralWidget(editor_);

    createMenus();
    statusBar()->showMessage("Готово");

    // Восстанавливаем геометрию окна из прошлого запуска.
    QSettings settings("CppCourse", "QtNotes");
    const QByteArray geometry = settings.value("geometry").toByteArray();
    if (!geometry.isEmpty()) {
        restoreGeometry(geometry);
    }

    // Документ сам сообщает об изменении (в т.ч. после undo/redo).
    connect(editor_->document(), &QTextDocument::modificationChanged, this,
            [this](bool) { updateTitle(); });
}

void NotesWindow::createMenus() {
    QMenu *fileMenu = menuBar()->addMenu("&Файл");

    QAction *newAction = fileMenu->addAction("&Новый");
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, &NotesWindow::newFile);

    QAction *openAction = fileMenu->addAction("&Открыть...");
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &NotesWindow::openFile);

    QAction *saveAction = fileMenu->addAction("&Сохранить");
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &NotesWindow::saveFile);

    QAction *saveAsAction = fileMenu->addAction("Сохранить &как...");
    saveAsAction->setShortcut(QKeySequence::SaveAs);
    connect(saveAsAction, &QAction::triggered, this, &NotesWindow::saveFileAs);

    fileMenu->addSeparator();

    QAction *exitAction = fileMenu->addAction("В&ыход");
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
}

void NotesWindow::updateTitle() {
    const QString name = currentFile_.isEmpty() ? "Без имени" : QFileInfo(currentFile_).fileName();
    const bool modified = editor_->document()->isModified();
    setWindowTitle(QString("Заметки — %1%2").arg(name, modified ? " *" : ""));
}

void NotesWindow::setCurrentFile(const QString &path) {
    currentFile_ = path;
    editor_->document()->setModified(false);
    updateTitle();
    statusBar()->showMessage(path.isEmpty() ? "Новый файл" : "Открыт: " + path, 4000);
}

bool NotesWindow::maybeSave() {
    if (!editor_->document()->isModified()) {
        return true;
    }

    const auto answer = QMessageBox::warning(
        this, "Несохранённые изменения",
        "Документ был изменён. Сохранить изменения?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);

    if (answer == QMessageBox::Save) {
        return saveFile();
    }
    return answer == QMessageBox::Discard;
}

void NotesWindow::newFile() {
    if (!maybeSave()) {
        return;
    }
    editor_->clear();
    setCurrentFile(QString());
}

void NotesWindow::openFile() {
    if (!maybeSave()) {
        return;
    }

    const QString path = QFileDialog::getOpenFileName(
        this, "Открыть заметку", QString(), "Текстовые файлы (*.txt);;Все файлы (*)");
    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(this, "Ошибка", "Не удалось открыть файл:\n" + file.errorString());
        return;
    }

    // Читаем как UTF-8 — так русский текст не превратится в «кракозябры».
    editor_->setPlainText(QString::fromUtf8(file.readAll()));
    setCurrentFile(path);
}

bool NotesWindow::saveFile() {
    if (currentFile_.isEmpty()) {
        return saveFileAs();
    }
    return writeToFile(currentFile_);
}

bool NotesWindow::saveFileAs() {
    QString path = QFileDialog::getSaveFileName(
        this, "Сохранить заметку", QString(), "Текстовые файлы (*.txt);;Все файлы (*)");
    if (path.isEmpty()) {
        return false;
    }
    if (QFileInfo(path).suffix().isEmpty()) {
        path += ".txt";
    }
    if (!writeToFile(path)) {
        return false;
    }
    setCurrentFile(path);
    return true;
}

bool NotesWindow::writeToFile(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::critical(this, "Ошибка", "Не удалось сохранить файл:\n" + file.errorString());
        return false;
    }

    file.write(editor_->toPlainText().toUtf8());
    editor_->document()->setModified(false);
    updateTitle();
    statusBar()->showMessage("Сохранено: " + path, 4000);
    return true;
}

void NotesWindow::closeEvent(QCloseEvent *event) {
    if (!maybeSave()) {
        event->ignore();
        return;
    }

    QSettings settings("CppCourse", "QtNotes");
    settings.setValue("geometry", saveGeometry());
    event->accept();
}
