#include <chrono>
#include <random>
#include <vector>
#include <string>
#include <curses.h>

using namespace std;
using namespace std::chrono;

// --- Глобальные переменные и структуры ---
bool game_exit = false;

struct vector2di {
    int x = 0;
    int y = 0;
};

// --- Прототипы функций ---
// Объявляем функции заранее, чтобы main мог их вызвать
void show_map(const vector2di& apple, const int& eaten_apples);
void move_snake(vector2di& snake_head, vector2di& vector_step, vector<vector2di>& snake_tail,
    vector2di& apple, vector2di rnd, int& eaten_apples);

// --- Основная функция программы ---
int main() {
    // Переключаем шрифт для отображения кириллицы (актуально для Windows)
    system("chcp 1251");

    // Инициализация экрана curses
    initscr();
    curs_set(0);      // Прячем курсор
    start_color();    // Запускаем цветной режим

    // Настройка цветовых пар (текст, фон)
    init_pair(1, COLOR_WHITE, COLOR_BLUE);   // Основной фон и текст
    init_pair(2, COLOR_MAGENTA, COLOR_BLUE); // Яблоко
    init_pair(3, COLOR_GREEN, COLOR_BLUE);   // Змейка
    init_pair(4, COLOR_RED, COLOR_BLUE);     // Сообщение о проигрыше
    init_pair(5, COLOR_YELLOW, COLOR_BLACK); // Счетчик очков

    bkgd(COLOR_PAIR(1)); // Установка цвета фона

    // Начальные параметры игры
    vector2di snake_head{ 10, 10 };
    vector2di vector_step{ 1, 0 };
    vector2di apple{ 15, 15 };
    vector2di rnd_apple;
    vector<vector2di> snake_tail;

    int frame_rate = 100;
    int eaten_apples = 0;

    // Инициализация генератора случайных чисел
    long long seed = system_clock::now().time_since_epoch().count();
    default_random_engine rnd(static_cast<unsigned int>(seed));
    uniform_int_distribution<int> apple_x(10, 97);
    uniform_int_distribution<int> apple_y(5, 22);

    keypad(stdscr, true); // Разрешаем использование стрелок
    noecho();            // Не отображаем нажимаемые клавиши

    // --- Игровой цикл ---
    while (!game_exit) {
        // Генерация потенциальных координат для нового яблока
        rnd_apple.x = apple_x(rnd);
        rnd_apple.y = apple_y(rnd);

        show_map(apple, eaten_apples);
        move_snake(snake_head, vector_step, snake_tail, apple, rnd_apple, eaten_apples);

        timeout(frame_rate); // Установка задержки кадра

        // Обработка ввода управления
        switch (getch()) {
        case KEY_UP:
            if (vector_step.y == 0) {
                vector_step.y = -1; vector_step.x = 0;
                frame_rate = 170;
            }
            break;
        case KEY_DOWN:
            if (vector_step.y == 0) {
                vector_step.y = 1; vector_step.x = 0;
                frame_rate = 170;
            }
            break;
        case KEY_LEFT:
            if (vector_step.x == 0) {
                vector_step.x = -1; vector_step.y = 0;
                frame_rate = 100;
            }
            break;
        case KEY_RIGHT:
            if (vector_step.x == 0) {
                vector_step.x = 1; vector_step.y = 0;
                frame_rate = 100;
            }
            break;
        case 'q':
            game_exit = true;
            break;
        default:
            break;
        }
    }

    endwin(); // Завершение работы с curses
    return 0;
}

// --- Реализация функций ---

void show_map(const vector2di& apple, const int& eaten_apples) {
    clear();
    move(2, 55);
    attrset(A_DIM | COLOR_PAIR(1));
    printw("Змейка\t\t");

    attrset(A_BOLD | COLOR_PAIR(5));
    printw(" количество собранных яблок < %s > ", to_string(eaten_apples).c_str());

    attrset(A_DIM | COLOR_PAIR(1));
    // Отрисовка границ поля
    for (int y = 4; y < 28; y++) {
        for (int x = 5; x < 112; x++) {
            if (y == 4 || y == 27 || x == 5 || x == 111) {
                mvprintw(y, x, "*");
            }
        }
    }

    // Отрисовка яблока
    attrset(A_BOLD | COLOR_PAIR(2));
    mvprintw(apple.y, apple.x, "@");
}

void move_snake(vector2di& snake_head, vector2di& vector_step, vector<vector2di>& snake_tail,
    vector2di& apple, vector2di rnd, int& eaten_apples) {

    attrset(A_BOLD | COLOR_PAIR(3));

    // Отрисовка хвоста
    for (auto const& segment : snake_tail) {
        mvprintw(segment.y, segment.x, "#");
    }

    // Движение головы
    snake_head.x += vector_step.x;
    snake_head.y += vector_step.y;

    // Проверка столкновений
    move(snake_head.y, snake_head.x);
    chtype char_at_pos = winch(stdscr) & A_CHARTEXT; // Получаем только символ без атрибутов цвета

    if (char_at_pos == '*' || char_at_pos == '#') {
        attrset(A_BOLD | COLOR_PAIR(4));
        mvprintw(13, 55, "Конец игры");
        mvprintw(14, 42, "Выход - < q >  Начать заново - < n >");

        while (true) {
            char ch = getch();
            if (ch == 'q') {
                game_exit = true;
                return;
            }
            if (ch == 'n') {
                // Сброс параметров для новой игры
                snake_head = { 10, 10 };
                vector_step = { 1, 0 };
                snake_tail.clear();
                apple = { 15, 15 };
                eaten_apples = 0;
                return;
            }
        }
    }

    // Проверка поедания яблока
    if (char_at_pos == '@') {
        eaten_apples++;
        snake_tail.push_back({ snake_head.x, snake_head.y });
        mvprintw(snake_head.y, snake_head.x, "$");

        // Генерация нового яблока, чтобы оно не попало на хвост
        do {
            apple.x = rnd.x;
            apple.y = rnd.y;
            move(apple.y, apple.x);
        } while ((winch(stdscr) & A_CHARTEXT) == '#');
    }
    else {
        // Обычное движение
        mvprintw(snake_head.y, snake_head.x, "$");
        if (!snake_tail.empty()) {
            snake_tail.erase(snake_tail.begin());
            snake_tail.push_back({ snake_head.x, snake_head.y });
        }
    }
}