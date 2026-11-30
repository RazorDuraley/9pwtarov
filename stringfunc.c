#include "stringfunc.h"
#include <stdlib.h>

/* UTF-8: возвращает длину символа в байтах (для некорректного байта — 1). */
static size_t utf8_len(const unsigned char *s, size_t n)
{
    unsigned char c;
    if (n == 0) return 0;
    c = s[0];
    if (c < 0x80) return 1;
    if ((c & 0xE0) == 0xC0 && n >= 2) return 2;
    if ((c & 0xF0) == 0xE0 && n >= 3) return 3;
    if ((c & 0xF8) == 0xF0 && n >= 4) return 4;
    return 1;
}

static unsigned int utf8_codepoint(const unsigned char *s, size_t n)
{
    size_t k = utf8_len(s, n);
    if (k == 1) return s[0];
    if (k == 2) return ((unsigned int)(s[0] & 0x1F) << 6) |
                         (unsigned int)(s[1] & 0x3F);
    if (k == 3) return ((unsigned int)(s[0] & 0x0F) << 12) |
                         ((unsigned int)(s[1] & 0x3F) << 6) |
                         (unsigned int)(s[2] & 0x3F);
    return ((unsigned int)(s[0] & 0x07) << 18) |
           ((unsigned int)(s[1] & 0x3F) << 12) |
           ((unsigned int)(s[2] & 0x3F) << 6) |
           (unsigned int)(s[3] & 0x3F);
}

/* Собственная проверка букв: ASCII, латиница расширенная и кириллица. */
static int is_letter(const unsigned char *s, size_t n)
{
    unsigned int cp = utf8_codepoint(s, n);
    if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z')) return 1;
    if ((cp >= 0x00C0 && cp <= 0x02AF) ||
        (cp >= 0x1E00 && cp <= 0x1EFF)) return 1;
    if ((cp >= 0x0400 && cp <= 0x052F) ||
        (cp >= 0x2DE0 && cp <= 0x2DFF) ||
        (cp >= 0xA640 && cp <= 0xA69F)) return 1;
    return 0;
}

static int is_digit(const unsigned char *s, size_t n)
{
    return n > 0 && s[0] >= '0' && s[0] <= '9';
}

static int is_word_char(const unsigned char *s, size_t n)
{
    return is_letter(s, n) || is_digit(s, n);
}

static int same_char(const unsigned char *a, size_t an,
                     const unsigned char *b, size_t bn)
{
    size_t i;
    if (an != bn) return 0;
    for (i = 0; i < an; ++i) if (a[i] != b[i]) return 0;
    return 1;
}

/* Задача 1: частоты UTF-8 символов; порядок — по возрастанию байтового кода. */
typedef struct {
    unsigned char bytes[4];
    size_t len;
    size_t count;
} Frequency;

int task1(const unsigned char *text, size_t length)
{
    Frequency *items = NULL;
    size_t used = 0, cap = 0, pos = 0, i, j;
    while (pos < length) {
        size_t n = utf8_len(text + pos, length - pos);
        for (i = 0; i < used; ++i)
            if (same_char(items[i].bytes, items[i].len, text + pos, n)) break;
        if (i == used) {
            if (used == cap) {
                size_t new_cap = cap ? cap * 2 : 32;
                Frequency *tmp = (Frequency *)realloc(items, new_cap * sizeof(*items));
                if (!tmp) { free(items); return 1; }
                items = tmp;
                cap = new_cap;
            }
            for (j = 0; j < n; ++j) items[used].bytes[j] = text[pos + j];
            items[used].len = n;
            items[used].count = 0;
            ++used;
        }
        ++items[i].count;
        pos += n;
    }

    /* Сортировка вставками по побайтовому порядку UTF-8. */
    for (i = 1; i < used; ++i) {
        Frequency key = items[i];
        j = i;
        while (j > 0) {
            size_t k = 0, m = items[j - 1].len < key.len ? items[j - 1].len : key.len;
            int cmp = 0;
            while (k < m && items[j - 1].bytes[k] == key.bytes[k]) ++k;
            if (k < m) cmp = items[j - 1].bytes[k] < key.bytes[k] ? -1 : 1;
            else if (items[j - 1].len != key.len)
                cmp = items[j - 1].len < key.len ? -1 : 1;
            if (cmp <= 0) break;
            items[j] = items[j - 1];
            --j;
        }
        items[j] = key;
    }

    for (i = 0; i < used; ++i) {
        if (items[i].len == 1 && items[i].bytes[0] == '\n') fputs("\\n", stdout);
        else if (items[i].len == 1 && items[i].bytes[0] == '\t') fputs("\\t", stdout);
        else if (items[i].len == 1 && items[i].bytes[0] == '\r') fputs("\\r", stdout);
        else if (items[i].len == 1 && items[i].bytes[0] < 32) {
            printf("\\x%02X", (unsigned int)items[i].bytes[0]);
        } else {
            fwrite(items[i].bytes, 1, items[i].len, stdout);
        }
        printf("\t%zu\n", items[i].count);
    }
    free(items);
    return 0;
}

/* Задача 2/8: добавить точку в непустую строку перед конечными пробелами. */
int task2_8(const unsigned char *text, size_t length)
{
    size_t start = 0, added = 0;
    while (start < length) {
        size_t end = start, significant;
        while (end < length && text[end] != '\n') ++end;
        significant = end;
        while (significant > start &&
               (text[significant - 1] == ' ' || text[significant - 1] == '\t' ||
                text[significant - 1] == '\r'))
            --significant;

        if (significant > start) {
            fwrite(text + start, 1, significant - start, stdout);
            if (text[significant - 1] != '.') {
                putchar('.');
                ++added;
            }
            fwrite(text + significant, 1, end - significant, stdout);
        } else {
            fwrite(text + start, 1, end - start, stdout);
        }
        if (end < length) putchar('\n');
        start = end < length ? end + 1 : length;
    }
    /* Пустой вход не создаёт строку; количество добавленных точек — отдельной строкой. */
    if (length == 0 || text[length - 1] != '\n') putchar('\n');
    printf("%zu\n", added);
    return 0;
}

/* Задача 3/10: повторные вхождения букв в пределах базового слова заменяются дефисом.
   Регистр учитывается; цифры входят в слово, но не участвуют в проверке повторов. */
int task3_10(const unsigned char *text, size_t length)
{
    size_t pos = 0, word_start = 0;
    unsigned char seen[512][4];
    size_t seen_len[512], seen_count = 0;
    int in_word = 0;

    while (pos < length) {
        size_t n = utf8_len(text + pos, length - pos);
        if (is_word_char(text + pos, n)) {
            size_t i;
            if (!in_word) { in_word = 1; seen_count = 0; }
            if (is_letter(text + pos, n)) {
                for (i = 0; i < seen_count; ++i)
                    if (same_char(seen[i], seen_len[i], text + pos, n)) break;
                if (i < seen_count) {
                    putchar('-');
                } else {
                    fwrite(text + pos, 1, n, stdout);
                    if (seen_count < 512) {
                        size_t k;
                        for (k = 0; k < n; ++k) seen[seen_count][k] = text[pos + k];
                        seen_len[seen_count++] = n;
                    }
                }
            } else {
                fwrite(text + pos, 1, n, stdout);
            }
        } else {
            fwrite(text + pos, 1, n, stdout);
            in_word = 0;
            seen_count = 0;
        }
        pos += n;
    }
    (void)word_start;
    return 0;
}

/* Задача 4/6: буква заменяется двоичной записью байтов её UTF-8-кода.
   Для каждого байта выводятся ровно 8 бит; цифры и разделители сохраняются. */
int task4_6(const unsigned char *text, size_t length)
{
    size_t pos = 0, i;
    while (pos < length) {
        size_t n = utf8_len(text + pos, length - pos);
        if (is_letter(text + pos, n)) {
            for (i = 0; i < n; ++i) {
                int bit;
                for (bit = 7; bit >= 0; --bit)
                    putchar((text[pos + i] & (1u << bit)) ? '1' : '0');
            }
        } else {
            fwrite(text + pos, 1, n, stdout);
        }
        pos += n;
    }
    return 0;
}
