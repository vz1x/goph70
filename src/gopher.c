#define _POSIX_C_SOURCE 200112L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>

#include "gopher.h"
#include "ansi_colors.h"

static char *find_char(const char *str, const char c)
{
	if (!str) return NULL;
	while (*str != '\0') {
		if (*str == c) return (char *)str;
		++str;
	}
	if (c == '\0') return (char *)str;
	return NULL;
}

int gopher_parse(char *s, GopherItem *out)
{
	if (!s || s[0] == '\0' || strcmp(s, ".") == 0) return -1;
	out->type = s[0];

	out->display = s + 1;
	char *tab1 = find_char(out->display, '\t');
	if (!tab1) return -1;
	*tab1 = '\0';
	
	out->selector = tab1 + 1;
	char *tab2 = find_char(out->selector, '\t');
	if (!tab2) return -1;
	*tab2 = '\0';

	out->host = tab2 + 1;
	char *tab3 = find_char(out->host, '\t');
	if (!tab3) return -1;
	*tab3 = '\0';

	char *port_str = tab3 + 1;
	char *tab4 = find_char(port_str, '\t');
	if (tab4) *tab4 = '\0';
	out->port = atoi(port_str);

	return 0;
}

char *gopher_recv_all(int sock, size_t *out_len)
{
	size_t cap = 4096;
	size_t len = 0;
	char *buf = malloc(cap);
	if (!buf) return NULL;

	while (1) {
		if (cap - len < 1024) {
			size_t new_cap = cap * 2;
			char *tmp = realloc(buf, new_cap);
			if (!tmp) {
				free(buf);
				return NULL;
			}
			buf = tmp;
			cap = new_cap;
		}

		ssize_t n = recv(sock, buf + len, cap - len - 1, 0);
		if (n < 0) { // ошибка сети
			free(buf);
			return NULL;
		}
		if (n == 0) { // все скачано, сервер закрыл соединение
			break;
		}
		len += (size_t)n;
	}
	buf[len] = '\0';
	if (out_len) *out_len = len;
	return buf;
}

// 0 - для 1 строки, 1 - до конца страницы, -1 - ошибка
int gopher_next_line(char **cursor, GopherItem *out)
{
	if (!cursor || !*cursor || **cursor == '\0') {
		return 1;
	}
	
	char *line = *cursor;
	char *next = find_char(line, '\n');

	if (next) {
		*next = '\0';
		if (next > line && *(next - 1) == '\r') {
			*(next - 1) = '\0';
		}
		*cursor = next + 1;
	} else {
		// это после .\r\n должно быть поэтому next и нет
		// + указатель должен быть на \0
		size_t len = strlen(line);
		if (len > 0 && line[len - 1] == '\r') {
			line[len - 1] = '\0';
		}
		*cursor = line + len;
	}

	// финальная строка с точкой
	if (strcmp(line, ".") == 0) {
		return 1;
	}

	if (gopher_parse(line, out) == 0) {
		return 0;
	}
	return -1;
}

static struct addrinfo *resolve_host(const char *host, int port)
{
	struct addrinfo hints = {0};
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;

	char port_str[6];
	snprintf(port_str, sizeof(port_str), "%d", port);
	
	struct addrinfo *res = NULL;
	int rc = getaddrinfo(host, port_str, &hints, &res);
	if (rc != 0) {
		fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rc));
		return NULL;
	}
	return res;
}

static int connect_to_host(const char *host, int port)
{
	struct addrinfo *servinfo = resolve_host(host, port);
	if (servinfo == NULL) {
		return -1;
	}
	
	int sock = -1;

	for (struct addrinfo *p = servinfo; p != NULL; p = p->ai_next) {
		sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
		if (sock < 0) continue; // не удалось, пробуем следующий

		if (connect(sock, p->ai_addr, p->ai_addrlen) == 0) break; // подключились

		// не смогли - закрываем сокет
		close(sock);
		sock = -1;
	}
	
	freeaddrinfo(servinfo);
	return sock;
}

static int send_all(int sock, const char *buf, size_t len)
{
	size_t total = 0;
	while (total < len) {
		ssize_t n = send(sock, buf + total, len - total, 0);
		if (n <= 0) return -1;
		total += (size_t)n;
	}
	return 0;
}

static int gopher_parse_page(GopherPage *page)
{
	char *cursor = page->raw;
	GopherItem g = {0};
	size_t cap = 0;

	int status;
	while ((status = gopher_next_line(&cursor, &g)) != 1) {
		if (status < 0) continue;
		
		if (page->count >= cap) {
			size_t new_cap = cap == 0 ? 16 : cap * 2;
			GopherItem *tmp = realloc(page->items, new_cap * sizeof(GopherItem));
			if (!tmp) return -1;
			page->items = tmp;
			cap = new_cap;
		}

		GopherItem *item = &page->items[page->count++];
		item->type = g.type;
		item->display = g.display;
		item->selector = g.selector;
		item->host = g.host;
		item->port = g.port;
	}
	return 0;
}

void gopher_page_free(GopherPage *page)
{
	if (!page) return;
	free(page->items);
	free(page->raw);
	memset(page, 0, sizeof(*page));
}

int gopher_fetch(const char *host, int port, const char *selector, char type, GopherPage *out_page)
{
	if (!host || !out_page) return -1;
	
	int sock = connect_to_host(host, port);
	if (sock < 0) {
		return -1;
	}

	const char *sel = selector ? selector : "";
	// лениво слева на право
	if (send_all(sock, sel, strlen(sel)) < 0 || send_all(sock, "\r\n", 2) < 0) {
		close(sock);
		return -1;
	}

	size_t raw_len = 0;
	char *raw_data = gopher_recv_all(sock, &raw_len);
	close(sock);
	if (!raw_data) return -1;

	memset(out_page, 0, sizeof(*out_page));
	out_page->raw = raw_data;
	out_page->raw_len = raw_len;

	// парсим только есть это меню 1 или поиск 7
	if (type == '1' || type == '7') {
		if (gopher_parse_page(out_page) < 0) {
			gopher_page_free(out_page);
			return -1;
		}
	}
	return 0;
}

int main(void)
{
	GopherPage page;

	if (gopher_fetch("gopher.floodgap.com", 70, "", '1', &page) == 0) {
		for (size_t i = 0; i < page.count; i++) {
			GopherItem *item = &page.items[i];


			char *type_prefix = NULL;
			char *style_start = "";
			char *style_end = "";
			switch (item->type) {
			case 'i':
				type_prefix = "";
				break;
			case '0':
				style_start = ANSI_GREEN;
				type_prefix = "FILE";
				style_end = ANSI_RESET;
				break;
			case '1':
				style_start = ANSI_UNDERLINE ANSI_CYAN;
				type_prefix = "DIR/";
				style_end = ANSI_RESET;
				break;
			case '7':
				style_start = ANSI_ITALIC ANSI_MAGENTA;
				type_prefix = "SRCH>";
				style_end = ANSI_RESET;
				break;
			case '9':
				style_start = ANSI_YELLOW;
				type_prefix = "BIN";
				style_end = ANSI_RESET;
				break;
			case 'I':
				type_prefix = "IMG";
				break;
			case 'g':
				type_prefix = "GIF";
				break;
			case '?':
				type_prefix = "?";
				break;
			default:
				printf("[%-4c] %s\n", item->type, item->display);
				break;
			}

			if (type_prefix) {
				printf("%-6s" "%s%s%s\n", type_prefix, style_start, item->display, style_end);
			}
		}
		gopher_page_free(&page);
	}
	
	return 0;
}
