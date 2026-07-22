#include "maker.h"

int is_blank_line(const char *s)
{
	while (*s == ' ' || *s == '\t') s++;
	return (*s == 0 || *s == '\n' || *s == '\r');
}

int is_slash4_line(const char *s)
{
	while (*s == ' ' || *s == '\t') s++;
	return strncmp(s, "////", 4) == 0;
}

int is_uncomment_line(const char *s)
{
	while (*s == ' ' || *s == '\t') s++;
	return strncmp(s, "//-- ", 5) == 0;
}

static int count_lines(char *lines[], int cap)
{
	int n = 0;
	while (n < cap && lines[n]) n++;
	return n;
}

void strip_lines(char *lines[], int cap)
{
	int n = count_lines(lines, cap);
	int removed[8192];
	for (int i = 0; i < n; i++) removed[i] = 0;

	for (int i = 0; i < n; i++)
		if (is_slash4_line(lines[i]))
			removed[i] = 1;

	for (int i = 0; i < n; i++)
	{
		if (!removed[i] || !is_blank_line(lines[i])) continue;
		int has_after = 0;
		for (int j = i + 1; j < n; j++)
		{
			if (removed[j] && is_blank_line(lines[j])) continue;
			if (removed[j] && !is_blank_line(lines[j])) continue;
			if (!removed[j] && is_blank_line(lines[j])) continue;
			has_after = 1;
			break;
		}
		if (!has_after) continue;
		int has_before = 0;
		for (int j = i - 1; j >= 0; j--)
		{
			if (removed[j] && is_blank_line(lines[j])) continue;
			if (removed[j] && !is_blank_line(lines[j])) continue;
			if (!removed[j] && is_blank_line(lines[j])) continue;
			has_before = 1;
			break;
		}
		if (!has_before) removed[i] = 1;
	}

	for (int i = 0; i < n - 1; i++)
	{
		if (removed[i]) continue;
		if (!is_blank_line(lines[i])) continue;
		if (removed[i + 1] && is_blank_line(lines[i + 1]))
			{ removed[i] = 1; continue; }
		if (!removed[i + 1] && is_blank_line(lines[i + 1]))
			removed[i] = 1;
	}

	int last_blank = -1;
	for (int i = 0; i < n; i++)
	{
		if (removed[i]) continue;
		if (is_blank_line(lines[i]))
		{
			if (last_blank >= 0 && !removed[last_blank])
			{
				int skip = 1;
				for (int j = last_blank + 1; j < i; j++)
					if (!removed[j]) { skip = 0; break; }
				if (skip) removed[i] = 1;
			}
			last_blank = i;
		}
		else last_blank = -1;
	}

	for (int i = 0; i < n; i++)
	{
		if (!removed[i]) continue;
		free(lines[i]);
		lines[i] = NULL;
	}

	for (int i = 0; i < n; i++)
	{
		if (!lines[i]) continue;
		if (!is_uncomment_line(lines[i])) continue;
		char *p = lines[i];
		while (*p == ' ' || *p == '\t') p++;
		char *repl = strdup(p + 5);
		if (!repl) continue;
		free(lines[i]);
		lines[i] = repl;
	}

	int w = 0;
	for (int i = 0; i < n; i++)
		if (lines[i])
			lines[w++] = lines[i];
	for (int i = w; i < n; i++)
		lines[i] = NULL;
}

void uncomment_lines(char *lines[], int cap)
{
	int n = count_lines(lines, cap);
	int changed = 0;

	for (int i = 0; i < n; i++)
	{
		char *p = lines[i];
		while (*p == ' ' || *p == '\t') p++;
		if (strncmp(p, "//-- ", 5) == 0)
		{
			char *repl = NULL;
			asprintf(&repl, "%s", p + 5);
			if (repl)
			{
				free(lines[i]);
				lines[i] = repl;
				changed = 1;
			}
		}
		else if (strncmp(p, "////", 4) == 0)
		{
			char *repl = NULL;
			asprintf(&repl, "\n");
			if (repl)
			{
				free(lines[i]);
				lines[i] = repl;
				changed = 1;
			}
		}
	}
	(void)changed;
}

static char *trim_nl(char *s)
{
	size_t len = strlen(s);
	while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) s[--len] = 0;
	return s;
}

void comment_block_lines(char *lines[], int cap)
{
	int n = count_lines(lines, cap);

	for (int i = 0; i < n; i++)
	{
		char *trimmed = strdup(lines[i]);
		if (!trimmed) continue;
		trim_nl(trimmed);
		char *p = trimmed;
		while (*p == ' ' || *p == '\t') p++;

		if (strcmp(p, "/*") == 0 && i + 1 < n)
		{
			for (int j = i + 1; j < n; j++)
			{
				char *t2 = strdup(lines[j]);
				if (!t2) break;
				trim_nl(t2);
				char *q = t2;
				while (*q == ' ' || *q == '\t') q++;

				if (strcmp(q, "*/") == 0)
				{
					free(lines[i]);
					asprintf(&lines[i], "//-- /*\n");
					free(t2);
					free(lines[j]);
					asprintf(&lines[j], "//-- */\n");
					i = j;
					break;
				}
				free(t2);
			}
		}
		free(trimmed);
	}
}

const char *abs_to_rel(const char *abs, const char *pwd)
{
	size_t plen = strlen(pwd);
	if (strncmp(abs, pwd, plen) != 0) return abs;
	if (abs[plen] == '/') return abs + plen + 1;
	if (abs[plen] == 0) return ".";
	return abs;
}
