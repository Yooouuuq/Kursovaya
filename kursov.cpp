#ifdef _WIN32
#include <windows.h>
#endif
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>

// Начальная емкость массива карт: выбрано значение 2,
// чтобы при записи третьего пациента сработало расширение памяти.
constexpr int START_SIZE = 2;

// Карточка одного пациента в регистратуре
class Patient {
private:
    // Поля закрыты от прямой записи извне, чтобы случайно не сбить ID или возраст
    int id_;                // Порядковый номер медицинской карты
    std::string name_;      // Фамилия, имя и отчество
    int age_;               // Полных лет (от 0 до 120)
    std::string diagnosis_; // Записанный диагноз
    std::string visitDate_; // Дата обращения (формат ДД.ММ.ГГГГ)
    bool inHospital_;       // true - лежит в стационаре, false - наблюдается дома

public:
    // Пустой конструктор нужен оператору new Patient[...],
    // который сначала создает массив заготовок без параметров.
    Patient() {
        id_ = 0;
        name_ = "";
        age_ = 0;
        diagnosis_ = "";
        visitDate_ = "";
        inHospital_ = false;
    }

    // Конструктор для заполнения всех шести полей новой карты
    Patient(int id, std::string name, int age, std::string diagnosis, std::string visitDate, bool inHospital) {
        id_ = id;
        name_ = name;
        age_ = age;
        diagnosis_ = diagnosis;
        visitDate_ = visitDate;
        inHospital_ = inHospital;
    }

    // Методы чтения полей (const запрещает менять состояние объекта внутри геттера)
    int getId() const { return id_; }
    std::string getName() const { return name_; }
    int getAge() const { return age_; }
    std::string getDiagnosis() const { return diagnosis_; }
    std::string getVisitDate() const { return visitDate_; }
    bool isInHospital() const { return inHospital_; }

    // Перевод пациента в стационар или выписка домой
    void setInHospital(bool status) {
        inHospital_ = status;
    }

    // Изменение диагноза пациента
    void setDiagnosis(std::string diagnosis) {
        diagnosis_ = diagnosis;
    }

    // Печать одной строки реестра по текущей карте
    void print() const {
        std::cout << "ID: " << id_
                  << " | ФИО: " << name_
                  << " | Возраст: " << age_
                  << " | Диагноз: " << diagnosis_
                  << " | Дата приема: " << visitDate_
                  << " | Статус: ";

        if (inHospital_) {
            std::cout << "В больнице\n";
        } else {
            std::cout << "Дома (амбулаторно)\n";
        }
    }
};

// Картотека клиники: хранит массив пациентов в динамической памяти
class Clinic {
private:
    Patient* list_;        // Указатель на первый элемент динамического массива
    int count_;            // Сколько ячеек массива уже занято картами
    int capacity_;         // Сколько всего ячеек выделено в памяти
    int nextId_;           // Счетчик номеров для новых карт (только растет)
    std::string filename_; // Путь к текстовому файлу базы

    // Удваивает размер буфера list_, когда свободные ячейки заканчиваются
    void expand() {
        int grownCapacity = capacity_ * 2;
        Patient* biggerArray = new Patient[grownCapacity];

        // Переносим сами объекты Patient в новый участок памяти
        for (int i = 0; i < count_; i++) {
            biggerArray[i] = list_[i];
        }

        // Освобождаем прежний массив и переводим указатель на новый
        delete[] list_;
        list_ = biggerArray;
        capacity_ = grownCapacity;
    }

public:
    // При создании картотеки выделяем стартовый буфер на START_SIZE карт
    Clinic(std::string filename) {
        filename_ = filename;
        capacity_ = START_SIZE;
        count_ = 0;
        nextId_ = 1;
        list_ = new Patient[capacity_];
    }

    // При уничтожении объекта Clinic возвращаем память массива системе
    ~Clinic() {
        delete[] list_;
    }

    // Построчная запись всех карт в текстовый файл (по 6 строк на карту)
    void saveToFile() const {
        std::ofstream file(filename_);
        for (int i = 0; i < count_; i++) {
            file << list_[i].getId() << "\n";
            file << list_[i].getName() << "\n";
            file << list_[i].getAge() << "\n";
            file << list_[i].getDiagnosis() << "\n";
            file << list_[i].getVisitDate() << "\n";
            file << list_[i].isInHospital() << "\n";
        }
        file.close();
    }

    // Чтение сохраненных карт при старте программы
    void loadFromFile() {
        std::ifstream file(filename_);
        if (!file.is_open()) {
            std::cout << "Файл " << filename_ << " не найден. Будет создан новый.\n";
            return;
        }

        int id = 0;
        std::string name;
        int age = 0;
        std::string diagnosis;
        std::string visitDate;
        bool inHospital = false;

        // Цикл идет, пока из файла удается прочитать номер следующей карты
        while (file >> id) {
            file.ignore();                 // Убираем '\n' после числа id перед getline
            std::getline(file, name);
            file >> age;
            file.ignore();                 // Убираем '\n' после числа age перед getline
            std::getline(file, diagnosis);
            std::getline(file, visitDate);
            file >> inHospital;
            file.ignore();                 // Убираем '\n' в конце записи

            if (count_ == capacity_) {
                expand();
            }

            list_[count_] = Patient(id, name, age, diagnosis, visitDate, inHospital);
            count_++;

            // Подтягиваем nextId_, чтобы новые номера не совпали со старыми
            if (id >= nextId_) {
                nextId_ = id + 1;
            }
        }

        file.close();
        std::cout << "Загружено медкарт из файла: " << count_ << "\n";
    }

    // Команда 1: вывести весь список пациентов
    void showAll() const {
        if (count_ == 0) {
            std::cout << "Список пациентов пуст.\n";
            return;
        }
        std::cout << "\n--- История приемов и реестр медицинских карт ---\n";
        for (int i = 0; i < count_; i++) {
            list_[i].print();
        }
    }

    // Команда 2: завести новую карту и сразу сохранить базу
    void addPatient(std::string name, int age, std::string diagnosis, std::string visitDate) {
        if (count_ == capacity_) {
            expand();
        }

        list_[count_] = Patient(nextId_, name, age, diagnosis, visitDate, false);
        std::cout << "Карта добавлена! Присвоен номер ID: " << nextId_ << "\n";

        count_++;
        nextId_++;
        saveToFile();
    }

    // Команда 3: поиск карт по части строки ФИО
    void searchByName(std::string query) const {
        bool found = false;
        for (int i = 0; i < count_; i++) {
            if (list_[i].getName().find(query) != std::string::npos) {
                list_[i].print();
                found = true;
            }
        }
        if (!found) {
            std::cout << "Пациент с таким ФИО не найден.\n";
        }
    }

    // Команда 4: поменять статус госпитализации по ID
    void changeStatus(int id, bool toHospital) {
        for (int i = 0; i < count_; i++) {
            if (list_[i].getId() == id) {
                list_[i].setInHospital(toHospital);
                saveToFile();
                std::cout << "Статус лечения обновлен.\n";
                return;
            }
        }
        std::cout << "Карта с таким ID не найдена.\n";
    }

    // Команда 5: изменить диагноз пациента по ID
    void changeDiagnosis(int id, std::string newDiagnosis) {
        for (int i = 0; i < count_; i++) {
            if (list_[i].getId() == id) {
                list_[i].setDiagnosis(newDiagnosis);
                saveToFile();
                std::cout << "Диагноз пациента обновлен.\n";
                return;
            }
        }
        std::cout << "Карта с таким ID не найдена.\n";
    }

    // Проверка, есть ли карта с указанным ID в массиве
    bool existsById(int id) const {
        for (int i = 0; i < count_; i++) {
            if (list_[i].getId() == id) {
                return true;
            }
        }
        return false;
    }

    // Команда 6: удалить карту и сдвинуть хвост массива влево на 1 позицию
    void removePatient(int id) {
        for (int i = 0; i < count_; i++) {
            if (list_[i].getId() == id) {
                for (int j = i; j < count_ - 1; j++) {
                    list_[j] = list_[j + 1];
                }
                count_--;
                saveToFile();
                std::cout << "Карта удалена.\n";
                return;
            }
        }
        std::cout << "Карта с таким ID не найдена.\n";
    }
};

// Чтение целого числа с очисткой ошибочного ввода и остатка строки до Enter
int readInt() {
    int value = 0;
    while (true) {
        if (std::cin >> value) {
            // Сбрасываем оставшийся символ '\n', чтобы следующий getline не получил пустую строку
            std::cin.ignore(10000, '\n');
            return value;
        }
        // Если введены буквы, снимаем блокировку потока и выбрасываем неверную строку
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "Ошибка! Введите целое число: ";
    }
}

// Чтение непустой текстовой строки с пробелами
std::string readText() {
    std::string text;
    std::getline(std::cin, text);
    while (text.empty()) {
        std::cout << "Поле не должно быть пустым. Повторите ввод: ";
        std::getline(std::cin, text);
    }
    return text;
}

// Проверка, что символ является цифрой от '0' до '9'
bool isDigitChar(char ch) {
    return ch >= '0' && ch <= '9';
}

// Чтение корректной даты приема в формате ДД.ММ.ГГГГ (не из будущего)
std::string readDate() {
    // Получаем текущую дату с компьютера через стандартную библиотеку <ctime>
    std::time_t now = std::time(nullptr);
    std::tm* current = std::localtime(&now);
    int curDay = current->tm_mday;
    int curMonth = current->tm_mon + 1;
    int curYear = current->tm_year + 1900;

    while (true) {
        std::string text = readText();

        // 1. Проверяем длину 10 символов и точки на нужных местах: ДД.ММ.ГГГГ
        if (text.size() != 10 || text[2] != '.' || text[5] != '.') {
            std::cout << "Ошибка! Введите дату в формате ДД.ММ.ГГГГ (например, 18.12.2026): ";
            continue;
        }

        // 2. Проверяем, что на местах дня, месяца и года стоят только цифры
        if (!isDigitChar(text[0]) || !isDigitChar(text[1]) ||
            !isDigitChar(text[3]) || !isDigitChar(text[4]) ||
            !isDigitChar(text[6]) || !isDigitChar(text[7]) ||
            !isDigitChar(text[8]) || !isDigitChar(text[9])) {
            std::cout << "Ошибка! Дата должна содержать только цифры и точки (ДД.ММ.ГГГГ): ";
            continue;
        }

        // 3. Переводим символы в числа дня, месяца и года
        int day = (text[0] - '0') * 10 + (text[1] - '0');
        int month = (text[3] - '0') * 10 + (text[4] - '0');
        int year = (text[6] - '0') * 1000 + (text[7] - '0') * 100 +
                   (text[8] - '0') * 10 + (text[9] - '0');

        // 4. Проверяем допустимый год и месяц (1..12)
        if (year < 2000 || month < 1 || month > 12) {
            std::cout << "Ошибка! Неверный месяц или год. Повторите ввод (ДД.ММ.ГГГГ): ";
            continue;
        }

        // 5. Определяем количество дней в выбранном месяце (с учетом високосного года)
        int maxDays = 31;
        if (month == 4 || month == 6 || month == 9 || month == 11) {
            maxDays = 30;
        } else if (month == 2) {
            bool isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
            maxDays = isLeap ? 29 : 28;
        }

        if (day < 1 || day > maxDays) {
            std::cout << "Ошибка! В этом месяце от 1 до " << maxDays << " дней. Повторите ввод: ";
            continue;
        }

        // 6. Запрещаем ввод даты из будущего (позже сегодняшнего дня)
        if (year > curYear ||
            (year == curYear && month > curMonth) ||
            (year == curYear && month == curMonth && day > curDay)) {
            std::cout << "Ошибка! Дата приема не может быть в будущем. Повторите ввод: ";
            continue;
        }

        return text;
    }
}

// Стартовая заставка со сведениями о программе и авторе
void printBanner() {
    std::cout << "==========================================================\n"
              << "  ИНФОРМАЦИОННАЯ СИСТЕМА «МЕДИЦИНСКАЯ КАРТА» (версия 1.0)\n"
              << "  Учет пациентов, диагнозов, дат приема и госпитализации\n"
              << "  Автор: Ибатуллин Амир Рамилевич, гр. 861-топ 243 (КНИТУ)\n"
              << "==========================================================\n";
}

// Команда 7: вывод краткой памятки для оператора
void printHelp() {
    std::cout << "\n--- Справка по работе с программой ---\n"
              << "1. Для выбора действия введите цифру от 0 до 7 и нажмите Enter.\n"
              << "2. Возраст пациента вводится целым числом от 0 до 120.\n"
              << "3. Дата приема вводится в формате ДД.ММ.ГГГГ и не может быть в будущем.\n"
              << "4. Удаление карты требует повторного подтверждения (1 - да, 0 - отмена).\n"
              << "5. Все изменения автоматически сохраняются в файл patients.txt.\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    printBanner();

    Clinic clinic("patients.txt");
    clinic.loadFromFile();

    int choice = -1;
    while (choice != 0) {
        std::cout << "\n=== МЕНЮ ПРОГРАММЫ ===\n"
                  << "1. Показать всех пациентов (история приемов)\n"
                  << "2. Добавить нового пациента\n"
                  << "3. Найти пациента по ФИО\n"
                  << "4. Изменить статус (больница / дом)\n"
                  << "5. Изменить диагноз по ID\n"
                  << "6. Удалить карту по ID\n"
                  << "7. Справка (помощь)\n"
                  << "0. Сохранить и выйти\n"
                  << "Выберите пункт: ";

        choice = readInt();

        if (choice == 1) {
            clinic.showAll();
        } else if (choice == 2) {
            std::cout << "Введите ФИО пациента: ";
            std::string name = readText();

            std::cout << "Введите возраст (0-120): ";
            int age = readInt();
            while (age < 0 || age > 120) {
                std::cout << "Ошибка! Возраст должен быть от 0 до 120: ";
                age = readInt();
            }

            std::cout << "Введите диагноз: ";
            std::string diagnosis = readText();

            std::cout << "Введите дату приема (ДД.ММ.ГГГГ, например 18.12.2026): ";
            std::string visitDate = readDate();

            clinic.addPatient(name, age, diagnosis, visitDate);
        } else if (choice == 3) {
            std::cout << "Введите ФИО для поиска: ";
            std::string query = readText();
            clinic.searchByName(query);
        } else if (choice == 4) {
            std::cout << "Введите ID карты: ";
            int id = readInt();
            std::cout << "1 - положить в больницу, 2 - выписать домой: ";
            int status = readInt();
            while (status != 1 && status != 2) {
                std::cout << "Ошибка! Введите 1 или 2: ";
                status = readInt();
            }
            clinic.changeStatus(id, status == 1);
        } else if (choice == 5) {
            std::cout << "Введите ID карты: ";
            int id = readInt();
            if (!clinic.existsById(id)) {
                std::cout << "Карта с таким ID не найдена.\n";
            } else {
                std::cout << "Введите новый диагноз: ";
                std::string newDiagnosis = readText();
                clinic.changeDiagnosis(id, newDiagnosis);
            }
        } else if (choice == 6) {
            std::cout << "Введите ID карты для удаления: ";
            int id = readInt();
            if (!clinic.existsById(id)) {
                std::cout << "Карта с таким ID не найдена.\n";
            } else {
                std::cout << "Подтвердите удаление карты ID " << id << " (1 - да, 0 - отмена): ";
                int confirm = readInt();
                if (confirm == 1) {
                    clinic.removePatient(id);
                } else {
                    std::cout << "Удаление отменено.\n";
                }
            }
        } else if (choice == 7) {
            printHelp();
        } else if (choice == 0) {
            clinic.saveToFile();
            std::cout << "Данные сохранены в patients.txt. Выход.\n";
        } else {
            std::cout << "Нет такого пункта меню. Введите число от 0 до 7.\n";
        }
    }

    return 0;
}