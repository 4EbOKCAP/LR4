#include <curses.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <algorithm>

using namespace std;

const int WIDTH = 40;
const int HEIGHT = 20;
const int INIT_LEN = 3;
const int WIN_SCORE = 10;

enum Direction { STOP, UP, DOWN, LEFT, RIGHT };

struct Point {
    int x, y;
    Point(int x = 0, int y = 0) : x(x), y(y) {}
};

// Глобальные переменные
vector<Point> snake;
Direction dir = RIGHT;
Point food;
int score = 0;
bool gameOver = false;
int speed = 150;
bool win = false;

// 1. Генерация еды в свободной клетке
void GenerateFood() {
    bool freeCellFound = false;
    while (!freeCellFound) {
        food.x = rand() % (WIDTH - 2) + 1;
        food.y = rand() % (HEIGHT - 2) + 1;
        freeCellFound = true;
        for (const auto& seg : snake) {
            if (seg.x == food.x && seg.y == food.y) {
                freeCellFound = false;
                break;
            }
        }
    }
}

// 2. Отрисовка ВИДИМЫХ границ
void DrawBorder() {
    attron(COLOR_PAIR(2) | A_BOLD);
    // Углы и горизонтальные линии
    mvaddch(0, 0, '+');
    for (int x = 1; x < WIDTH - 1; ++x)
        mvaddch(0, x, '-');
    mvaddch(0, WIDTH - 1, '+');

    mvaddch(HEIGHT - 1, 0, '+');
    for (int x = 1; x < WIDTH - 1; ++x)
        mvaddch(HEIGHT - 1, x, '-');
    mvaddch(HEIGHT - 1, WIDTH - 1, '+');

    // Вертикальные линии
    for (int y = 1; y < HEIGHT - 1; ++y) {
        mvaddch(y, 0, '|');
        mvaddch(y, WIDTH - 1, '|');
    }
    attroff(COLOR_PAIR(2) | A_BOLD);
}

// 3. Отрисовка змейки
void DrawSnake() {
    attron(COLOR_PAIR(3));
    for (size_t i = 0; i < snake.size(); ++i) {
        mvaddch(snake[i].y, snake[i].x, (i == 0) ? 'O' : 'o');
    }
    attroff(COLOR_PAIR(3));
}

// 4. Отрисовка еды
void DrawFood() {
    attron(COLOR_PAIR(1) | A_BOLD);
    mvaddch(food.y, food.x, '*');
    attroff(COLOR_PAIR(1) | A_BOLD);
}

// 5. Проверка столкновений
bool CheckCollision() {
    Point head = snake[0];
    // Стены
    if (head.x <= 0 || head.x >= WIDTH - 1 || head.y <= 0 || head.y >= HEIGHT - 1)
        return true;
    // Тело
    for (size_t i = 1; i < snake.size(); ++i) {
        if (snake[i].x == head.x && snake[i].y == head.y)
            return true;
    }
    return false;
}

// 6. Обработка ввода
void ProcessInput() {
    int ch = getch();
    if (ch == ERR) return;

    switch (ch) {
    case KEY_UP:    if (dir != DOWN)  dir = UP;    break;
    case KEY_DOWN:  if (dir != UP)    dir = DOWN;  break;
    case KEY_LEFT:  if (dir != RIGHT) dir = LEFT;  break;
    case KEY_RIGHT: if (dir != LEFT)  dir = RIGHT; break;
    }

    switch (tolower(ch)) {
    case 'w': if (dir != DOWN)  dir = UP;    break;
    case 's': if (dir != UP)    dir = DOWN;  break;
    case 'a': if (dir != RIGHT) dir = LEFT;  break;
    case 'd': if (dir != LEFT)  dir = RIGHT; break;
    case 27:  gameOver = true;               break;
    case 'q': case 'Q': gameOver = true;     break;
    }
}

// 7. Обновление логики игры
void UpdateGame() {
    if (dir == STOP) return;

    Point newHead = snake[0];
    switch (dir) {
    case UP:    newHead.y--; break;
    case DOWN:  newHead.y++; break;
    case LEFT:  newHead.x--; break;
    case RIGHT: newHead.x++; break;
    }

    // Поедание еды
    if (newHead.x == food.x && newHead.y == food.y) {
        snake.insert(snake.begin(), newHead);
        score++;

        if (score >= WIN_SCORE) {
            gameOver = true;
            win = true;
            return;
        }

        GenerateFood();
        // Ускорение (минимум 50 мс)
        speed = max(50, 150 - score * 5);
        timeout(speed);

        // Проверка победы по заполнению поля (оставляем как доп. условие)
        if (snake.size() == (WIDTH - 2) * (HEIGHT - 2)) {
            gameOver = true;
            win = true;
            return;
        }
    }
    else {
        snake.insert(snake.begin(), newHead);
        snake.pop_back();
    }

    if (CheckCollision()) {
        gameOver = true;
        win = false;
    }
}

// 8. Отрисовка кадра
void Render() {
    erase();
    DrawBorder();
    DrawFood();
    DrawSnake();

    attron(COLOR_PAIR(4) | A_BOLD);
    mvprintw(0, 2, "Score: %d/%d", score, WIN_SCORE); 
    mvprintw(0, WIDTH - 12, "ESC - Exit");

    mvprintw(HEIGHT - 1, 2, "Need: %d point", WIN_SCORE);

    attroff(COLOR_PAIR(4) | A_BOLD);

    refresh();
}

// 9. Инициализация игры
void InitGame() {
    snake.clear();
    int startX = WIDTH / 2;
    int startY = HEIGHT / 2;
    for (int i = 0; i < INIT_LEN; ++i) {
        snake.push_back(Point(startX - i, startY));
    }
    dir = RIGHT;
    score = 0;
    speed = 150;
    gameOver = false;
    win = false;
    GenerateFood();
    timeout(speed);
}

int main() {
    setlocale(LC_ALL, "");
    initscr();
    curs_set(0);
    keypad(stdscr, TRUE);
    noecho();
    start_color();

    // Настройка цветовых пар
    init_pair(1, COLOR_RED, COLOR_BLACK);    // Еда
    init_pair(2, COLOR_CYAN, COLOR_BLACK);   // Границы
    init_pair(3, COLOR_GREEN, COLOR_BLACK);  // Змейка
    init_pair(4, COLOR_YELLOW, COLOR_BLACK); // UI

    srand(static_cast<unsigned>(time(nullptr)));
    InitGame();

    // === Игровой цикл ===
    while (!gameOver) {
        ProcessInput();
        UpdateGame();

        if (!gameOver) {
            Render();
        }
    }

    erase();
    attron(COLOR_PAIR(4) | A_BOLD);

    if (win) {
        mvprintw(HEIGHT / 2 - 2, WIDTH / 2 - 8, "╔════════════════════╗");
        mvprintw(HEIGHT / 2 - 1, WIDTH / 2 - 8, "║                    ║");
        mvprintw(HEIGHT / 2, WIDTH / 2 - 8, "║     WIN!      ║");
        mvprintw(HEIGHT / 2 + 1, WIDTH / 2 - 8, "║                    ║");
        mvprintw(HEIGHT / 2 + 2, WIDTH / 2 - 8, "╚════════════════════╝");
        mvprintw(HEIGHT / 2 + 4, WIDTH / 2 - 9, "Score: %d", score);
        mvprintw(HEIGHT / 2 + 5, WIDTH / 2 - 11, "Win!");
    }
    else {
        mvprintw(HEIGHT / 2 - 1, WIDTH / 2 - 6, "______________");
        mvprintw(HEIGHT / 2, WIDTH / 2 - 6, "| Game Over! |");
        mvprintw(HEIGHT / 2 + 1, WIDTH / 2 - 6, "L-------------");
        mvprintw(HEIGHT / 2 + 3, WIDTH / 2 - 9, "Score: %d", score);
        mvprintw(HEIGHT / 2 + 4, WIDTH / 2 - 13, "Need: %d point", WIN_SCORE);
    }

    mvprintw(HEIGHT / 2 + 7, WIDTH / 2 - 10, "Press any key...");
    attroff(COLOR_PAIR(4) | A_BOLD);
    refresh();

    timeout(-1);
    getch();

    endwin();


#ifdef _WIN32
    system("pause");
#else
    std::cout << "\nPress Enter to exit...";
    std::cin.get();
#endif

    return 0;
}