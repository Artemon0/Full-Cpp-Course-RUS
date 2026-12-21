#ifndef STUDENT_H
#define STUDENT_H

#include <string>

/*
 * Заголовочный файл класса Student
 * Демонстрирует разделение объявления и реализации класса
 *
 * В заголовках не используем "using namespace std;" — иначе в файлах,
 * которые подключают этот заголовок, возникает конфликт имён (например,
 * std::byte и byte из <windows.h> в C++17).
 */

class Student {
private:
    std::string name;
    int age;
    double gpa;

public:
    // Конструктор
    Student(std::string name, int age, double score);

    // Геттеры
    std::string getName() const;
    int getAge() const;
    double getGPA() const;

    // Сеттеры
    void setGPA(double score);

    // Методы
    void showInfo() const;
    bool isExcellent() const;
};

#endif // STUDENT_H
