/*
 * ============================================================================
 * Урок 10.3: Заметки на Qt
 * Тема: QMainWindow, меню, QAction, файлы, QSettings, closeEvent
 * ============================================================================
 */

#pragma once

#include <QMainWindow>
#include <QString>

class QTextEdit;

class NotesWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit NotesWindow(QWidget *parent = nullptr);

protected:
    // Событие закрытия окна: спросить о несохранённых изменениях.
    void closeEvent(QCloseEvent *event) override;

private slots:
    void newFile();
    void openFile();
    bool saveFile();
    bool saveFileAs();

private:
    void createMenus();
    void updateTitle();
    void setCurrentFile(const QString &path);
    bool maybeSave();
    bool writeToFile(const QString &path);

    QTextEdit *editor_ = nullptr;
    QString currentFile_;
};
