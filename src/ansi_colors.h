#ifndef ANSI_COLORS_H
#define ANSI_COLORS_H

// Сброс всех стилей и цветов
#define ANSI_RESET          "\033[0m"

// Стили текста
#define ANSI_BOLD           "\033[1m"   // Жирный (повышенная яркость)
#define ANSI_DIM            "\033[2m"   // Тусклый / приглушённый
#define ANSI_ITALIC         "\033[3m"   // Курсив (поддерживается не везде)
#define ANSI_UNDERLINE      "\033[4m"   // Подчёркнутый
#define ANSI_BLINK          "\033[5m"   // Мигающий (часто игнорируется)
#define ANSI_INVERSE        "\033[7m"   // Инверсия (меняет цвет текста и фона местами)
#define ANSI_HIDDEN         "\033[8m"   // Скрытый текст
#define ANSI_STRIKE         "\033[9m"   // Зачёркнутый

// Обычные цвета текста (Foreground)
#define ANSI_BLACK          "\033[30m"
#define ANSI_RED            "\033[31m"
#define ANSI_GREEN          "\033[32m"
#define ANSI_YELLOW         "\033[33m"
#define ANSI_BLUE           "\033[34m"
#define ANSI_MAGENTA        "\033[35m"
#define ANSI_CYAN           "\033[36m"
#define ANSI_WHITE          "\033[37m"

// Яркие цвета текста (High Intensity / Bright)
#define ANSI_BRIGHT_BLACK   "\033[90m"  // Тёмно-серый (отлично для комментариев и рамок)
#define ANSI_BRIGHT_RED     "\033[91m"
#define ANSI_BRIGHT_GREEN   "\033[92m"
#define ANSI_BRIGHT_YELLOW  "\033[93m"
#define ANSI_BRIGHT_BLUE    "\033[94m"
#define ANSI_BRIGHT_MAGENTA "\033[95m"
#define ANSI_BRIGHT_CYAN    "\033[96m"
#define ANSI_BRIGHT_WHITE   "\033[97m"

// Цвета фона (Background)
#define ANSI_BG_BLACK       "\033[40m"
#define ANSI_BG_RED         "\033[41m"
#define ANSI_BG_GREEN       "\033[42m"
#define ANSI_BG_YELLOW      "\033[43m"
#define ANSI_BG_BLUE        "\033[44m"
#define ANSI_BG_MAGENTA     "\033[45m"
#define ANSI_BG_CYAN        "\033[46m"
#define ANSI_BG_WHITE       "\033[47m"

// Яркие цвета фона (Bright Background)
#define ANSI_BG_BRIGHT_BLACK   "\033[100m"
#define ANSI_BG_BRIGHT_RED     "\033[101m"
#define ANSI_BG_BRIGHT_GREEN   "\033[102m"
#define ANSI_BG_BRIGHT_YELLOW  "\033[103m"
#define ANSI_BG_BRIGHT_BLUE    "\033[104m"
#define ANSI_BG_BRIGHT_MAGENTA "\033[105m"
#define ANSI_BG_BRIGHT_CYAN    "\033[106m"
#define ANSI_BG_BRIGHT_WHITE   "\033[107m"

// Готовые комбинации под интерфейсы и Gopher
#define ANSI_BOLD_RED       "\033[1;31m" // Ошибки
#define ANSI_BOLD_GREEN     "\033[1;32m" // Успех / активный статус
#define ANSI_BOLD_YELLOW    "\033[1;33m" // Предупреждения / поиск
#define ANSI_BOLD_BLUE      "\033[1;34m" // Директории
#define ANSI_BOLD_CYAN      "\033[1;36m" // Активные ссылки
#define ANSI_SELECTED       "\033[7;1m"  // Выделенная строка (инверсия + жирный)

#endif // ANSI_COLORS_H
