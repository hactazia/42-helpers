#include "maker.h"

static void collect_c_files(const char *dir, char *files, size_t *len)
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
			collect_c_files(path, files, len);
		}
		else if (de->d_type == DT_REG)
		{
			const char *dot = strrchr(de->d_name, '.');
			if (dot && strcmp(dot, ".c") == 0)
			{
				int add = snprintf(files + *len, MAX_PATH * 32 - *len, " %s", path);
				if (add > 0) *len += add;
			}
		}
	}
	closedir(d);
}

int build_project(const Config *cfg, const char *base_dir)
{
	char dist_path[MAX_PATH + 64];
	snprintf(dist_path, sizeof(dist_path), "%s/%s", base_dir, cfg->dst_dir);

	char files[MAX_PATH * 32];
	files[0] = 0;
	size_t len = 0;
	collect_c_files(dist_path, files, &len);

	if (len == 0) { fprintf(stderr, "no .c files found in %s\n", dist_path); return 1; }

	char bin_path[MAX_PATH + 64];
	snprintf(bin_path, sizeof(bin_path), "%s/ecc", base_dir);

	char cmd[MAX_PATH * 32 + 256];
	snprintf(cmd, sizeof(cmd), "cc -Wall -Werror -Wextra%s -o %s", files, bin_path);
	printf("build : %s\n", cmd);
	return system(cmd);
}
