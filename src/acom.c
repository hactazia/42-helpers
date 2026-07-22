#include "maker.h"

static const char *g_pwd;

static void process_file(const char *path, void (*fn)(char *[], int))
{
	FILE *in = fopen(path, "r");
	if (!in) return;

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

	fn(lines, sizeof(lines)/sizeof(lines[0]));

	count = 0;
	while (count < (int)(sizeof(lines)/sizeof(lines[0])) && lines[count]) count++;
	if (count == 0) return;

	FILE *out = fopen(path, "w");
	if (!out) { for (int i = 0; i < count; i++) free(lines[i]); return; }
	for (int i = 0; i < count; i++)
	{
		fputs(lines[i], out);
		free(lines[i]);
	}
	fclose(out);
	printf("acom : %s\n", abs_to_rel(path, g_pwd));
}

static void scan_dir(const char *dir, const Config *cfg, void (*fn)(char *[], int))
{
	DIR *d = opendir(dir);
	if (!d) return;
	struct dirent *de;
	char path[MAX_PATH * 2];
	while ((de = readdir(d)))
	{
		if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
		snprintf(path, sizeof(path), "%s/%s", dir, de->d_name);
		if (de->d_type == DT_DIR)
		{
			if (strcmp(de->d_name, ".git") == 0) continue;
			if (is_ignored_dir(cfg, de->d_name)) continue;
			scan_dir(path, cfg, fn);
		}
		else if (de->d_type == DT_REG)
		{
			if (is_allowed_ext(cfg, de->d_name))
				process_file(path, fn);
		}
	}
	closedir(d);
}

int main(int argc, char **argv)
{
	Config cfg;
	memset(&cfg, 0, sizeof(cfg));
	strncpy(cfg.dst_dir, DIST_DIR, MAX_PATH - 1);

	config_load_global(&cfg);

	char pwd[MAX_PATH];
	if (!getcwd(pwd, sizeof(pwd))) { perror("getcwd"); config_free(&cfg); return 1; }
	config_load_local(&cfg, pwd);

	g_pwd = pwd;

	void (*fn)(char *[], int) = comment_block_lines;
	if (argc >= 2 && (strcmp(argv[1], "--uncomment") == 0 || strcmp(argv[1], "-u") == 0))
		fn = uncomment_lines;

	scan_dir(pwd, &cfg, fn);
	config_free(&cfg);
	printf("done.\n");
	return 0;
}
