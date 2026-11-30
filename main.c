/*
 * Практическая работа №10 — «Символьные строки и строковые функции».
 *
 * Получение варианта:
 * Номер зачётной книжки: 111260309, последняя цифра d = 9.
 * Первая строка файла pushkin.txt: «Александр Сергеевич Пушкин» — 3 слова.
 * Индекс строки таблицы: i = (d + число слов) mod 10 = (9 + 3) mod 10 = 2.
 * По строке 2 таблицы: Блок 2 — задача 8, Блок 3 — задача 10,
 * Блок 4 — задача 6. Блок 1 является обязательным для всех вариантов.
 *
 * ENCODING: UTF-8
 * Бинарный код буквы в задаче 4/6 — последовательность 8-битных кодов
 * всех байтов её UTF-8-представления.
 */
#include "stringfunc.h"
#include <stdlib.h>

static int text_equal(const char *a, const char *b)
{
    size_t i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return 0;
        ++i;
    }
    return a[i] == b[i];
}

static int read_all(unsigned char **out, size_t *out_len)
{
    size_t used = 0, cap = 4096;
    unsigned char *buf = (unsigned char *)malloc(cap);
    int ch;
    if (!buf) return 0;
    while ((ch = getchar()) != EOF) {
        if (used == cap) {
            size_t new_cap = cap * 2;
            unsigned char *tmp = (unsigned char *)realloc(buf, new_cap);
            if (!tmp) { free(buf); return 0; }
            buf = tmp;
            cap = new_cap;
        }
        buf[used++] = (unsigned char)ch;
    }
    *out = buf;
    *out_len = used;
    return 1;
}

int main(int argc, char **argv)
{
    unsigned char *text = NULL;
    size_t length = 0;
    int result;

    if (argc != 2) {
        fprintf(stderr, "Используйте: ./main <маршрут> < input > output\n");
        return 2;
    }
    if (!read_all(&text, &length)) {
        fprintf(stderr, "Ошибка чтения или выделения памяти.\n");
        return 1;
    }

    if (text_equal(argv[1], "1")) result = task1(text, length);
    else if (text_equal(argv[1], "2/8")) result = task2_8(text, length);
    else if (text_equal(argv[1], "3/10")) result = task3_10(text, length);
    else if (text_equal(argv[1], "4/6")) result = task4_6(text, length);
    else {
        fprintf(stderr, "Маршрут не входит в данный вариант: 1, 2/8, 3/10, 4/6.\n");
        free(text);
        return 4;
    }

    free(text);
    return result;
}
