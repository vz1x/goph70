#ifndef GOPHER_H
#define GOPHER_H

#include <stddef.h>

typedef struct {
	char type;
	const char *display;
	const char *selector;
	const char *host;
	int port;
} GopherItem;

typedef struct {
	char *raw;
	size_t raw_len;
	GopherItem *items;
	size_t count;
} GopherPage;

/*
  Скачивает по сети
  меню 1. поиск 7.
  возврат -1 если ошибка, 0 если ок.
*/
int gopher_fetch(const char *host, int port, const char *selector, char type, GopherPage *out_page);

// освобождает всю память связанную со страницей
void gopher_page_free(GopherPage *page);

#endif
