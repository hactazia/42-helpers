#include "maker.h"

static void rmtree(const char *path)
{
	DIR *d = opendir(path);
	if (!d) return;
	struct dirent *de;
	char sub[MAX_PATH * 2];
	while ((de = readdir(d)))
	{
		if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
		if (strcmp(de->d_name, ".git") == 0) continue;
		snprintf(sub, sizeof(sub), "%s/%s", path, de->d_name);
		if (de->d_type == DT_DIR)
			rmtree(sub);
		else
			unlink(sub);
	}
	closedir(d);
	rmdir(path);
}

int copy_and_strip(const char *src, const char *dst, int strip)
{
	FILE *in = fopen(src, "r");
	if (!in) { fprintf(stderr, "not found : %s\n", src); return -1; }

	char *lines[8192];
	int count = 0;
	char buf[MAX_LINE];
	while (fgets(buf, sizeof(buf), in) && count < (int)(sizeof(lines)/sizeof(lines[0])))
	{
		lines[count] = strdup(buf);
		if (!lines[count]) break;
		count++;
	}
	fclose(in);
	for (int i = count; i < (int)(sizeof(lines)/sizeof(lines[0])); i++) lines[i] = NULL;

	if (strip)
		strip_lines(lines, sizeof(lines)/sizeof(lines[0]));

	count = 0;
	while (count < (int)(sizeof(lines)/sizeof(lines[0])) && lines[count]) count++;

	FILE *out = fopen(dst, "w");
	if (!out) { for (int i = 0; i < count; i++) free(lines[i]); return -1; }
	for (int i = 0; i < count; i++)
	{
		fputs(lines[i], out);
		free(lines[i]);
	}
	fclose(out);
	return 0;
}

static void ensure_dir(const char *path)
{
	char tmp[MAX_PATH + 64];
	strncpy(tmp, path, sizeof(tmp) - 1);
	tmp[sizeof(tmp) - 1] = 0;
	char *slash = strrchr(tmp, '/');
	if (!slash) return;
	*slash = 0;
	char *p = tmp;
	if (*p == '/') p++;
	while (*p)
	{
		if (*p == '/')
		{
			*p = 0;
			mkdir(tmp, 0755);
			*p = '/';
		}
		p++;
	}
	mkdir(tmp, 0755);
}

static int process_one(const Config *cfg, const char *file, const char *base_dir)
{
	char src[MAX_PATH], dst[MAX_PATH];
	if (*file == '.' && *(file + 1) == '/') file += 2;
	if (strncmp(file, cfg->dst_dir, strlen(cfg->dst_dir)) == 0
		&& (file[strlen(cfg->dst_dir)] == '/' || file[strlen(cfg->dst_dir)] == 0))
	{
		printf("ignored : %s\n", file);
		return 0;
	}
	snprintf(src, sizeof(src), "%s/%s", base_dir, file);
	if (access(src, R_OK) != 0) { fprintf(stderr, "not found : %s\n", file); return 0; }
	snprintf(dst, sizeof(dst), "%s/%s/%s", base_dir, cfg->dst_dir, file);
	return copy_and_strip(src, dst, 1);
}

static void scan_dir(const Config *cfg, const char *base_dir, const char *rel, FILE *list)
{
	DIR *d = opendir(rel[0] ? rel : ".");
	if (!d) return;
	struct dirent *de;
	while ((de = readdir(d)))
	{
		if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
		char full[MAX_PATH];
		snprintf(full, sizeof(full), "%s%s%s", rel, (rel[0] ? "/" : ""), de->d_name);
		if (de->d_type == DT_DIR)
		{
			if (strcmp(de->d_name, cfg->dst_dir) == 0 || strcmp(de->d_name, ".git") == 0) continue;
			if (is_ignored_dir(cfg, de->d_name)) continue;
			char next[MAX_PATH];
			snprintf(next, sizeof(next), "%s%s%s", rel, (rel[0] ? "/" : ""), de->d_name);
			scan_dir(cfg, base_dir, next, list);
		}
		else if (de->d_type == DT_REG)
		{
			if (is_allowed_ext(cfg, de->d_name))
				fprintf(list, "%s\n", full);
			else
				printf("ignored : %s\n", full);
		}
	}
	closedir(d);
}

int process_files(const Config *cfg, const char *base_dir)
{
	char dst_full[MAX_PATH + 64];
	snprintf(dst_full, sizeof(dst_full), "%s/%s", base_dir, cfg->dst_dir);
	rmtree(dst_full);
	mkdir(dst_full, 0755);

	if (cfg->list_file && *cfg->list_file)
	{
		FILE *fl = fopen(cfg->list_file, "r");
		if (!fl) { fprintf(stderr, "list not found : %s\n", cfg->list_file); return 1; }
		char line[MAX_PATH];
		while (fgets(line, sizeof(line), fl))
		{
			size_t len = strlen(line);
			while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = 0;
			if (len == 0) continue;
			char dst_path[MAX_PATH + 64];
			snprintf(dst_path, sizeof(dst_path), "%s/%s/%s", base_dir, cfg->dst_dir, line);
			ensure_dir(dst_path);
			process_one(cfg, line, base_dir);
			printf("copied : %s\n", line);
		}
		fclose(fl);
	}
	else
	{
		FILE *tmp = tmpfile();
		if (!tmp) { perror("tmpfile"); return 1; }
		scan_dir(cfg, base_dir, "", tmp);
		rewind(tmp);
		char line[MAX_PATH];
		while (fgets(line, sizeof(line), tmp))
		{
			size_t len = strlen(line);
			while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = 0;
			if (len == 0) continue;
			char dst_path[MAX_PATH + 64];
			snprintf(dst_path, sizeof(dst_path), "%s/%s/%s", base_dir, cfg->dst_dir, line);
			ensure_dir(dst_path);
			process_one(cfg, line, base_dir);
			printf("copied : %s\n", line);
		}
		fclose(tmp);
	}
	return 0;
}
