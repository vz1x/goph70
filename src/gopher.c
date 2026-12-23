#define _POSIX_C_SOURCE 200112L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>

struct gopher_str {
	char type;
	char *display;
	char *selector;
	char *host;
	int port;
};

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

int gopher_parse(char *s, struct gopher_str *out)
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

int main(void)
{
	// 1. получить IP
	struct addrinfo hints = {0}, *res;
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;

	if (getaddrinfo("gopher.floodgap.com", "70", &hints, &res) != 0) {
		perror("getaddrinfo");
		return 1;
	}
	
	// 2. создать сокет
	int sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
	if (sock < 0) {
		perror("socket");
		freeaddrinfo(res);
		return 1;
	}
	
	// 3. Подключиться к сокету
	if (connect(sock, res->ai_addr, res->ai_addrlen) < 0) {
		perror("connect");
		close(sock);
		freeaddrinfo(res);
		return 1;
	}
	freeaddrinfo(res);

	// 4. Отправить сообщение
	const char *req = "\r\n";
	send(sock, req, strlen(req), 0);
	
	// 5. Получить ответ
	/*
	char buf[1024];
	ssize_t bytes;
	while ((bytes = recv(sock, buf, sizeof(buf) - 1, 0)) > 0) {
		buf[bytes] = '\0';
		printf("|%s|\n", buf);
	}
	*/

	size_t page_len = 0;
	char *page = gopher_recv_all(sock, &page_len);
	if (!page) return 1;

	char *line = page;
	while (line && *line != '\0') {
		char *next = find_char(line, '\n');

		if (next) {
			*next = '\0';

			if (next > line && *(next - 1) == '\r') {
				*(next - 1) = '\0';
			}

			++next;
		} else {
			// это после .\r\n должно быть поэтому next и нет
			// + указатель должен быть на \0
			size_t len = strlen(line);
			if (len > 0 && line[len - 1] == '\r') {
				line[len - 1] = '\0';
			}
		}

		// финальная строка с точкой
		if (strcmp(line, ".") == 0) {
			break;
		}

		struct gopher_str item = {0};
		if (gopher_parse(line, &item) == 0) {
			//printf("[%c] %s -> %s (%s:%d)\n", 
			//	   item.type, item.display, item.selector, item.host, item.port);
			printf("%s\n", item.display);
		}

		// переход к следующей строке
		line = next;
	}

	free(page);
	page = NULL;
	
	// 6. закрыть сокет
	close(sock);
	printf("Hello, Gopher!\n");
	return 0;
}
