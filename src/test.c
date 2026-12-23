#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

int main(void)
{
	char s[] = "iWelcome to Floodgap Systems' official gopher server.\t\terror.host\t1";
	struct gopher_str g = {0};
	if (gopher_parse(s, &g) != 0) printf("error");

	printf("|%c|\n", g.type);
	printf("|%s|\n", g.display);
	printf("|%s|\n", g.selector);
	printf("|%s|\n", g.host);
	printf("|%d|\n", g.port);

	return 0;
}
