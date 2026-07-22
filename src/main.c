#include "maker.h"

int main(int argc, char **argv)
{
	Config cfg;
	memset(&cfg, 0, sizeof(cfg));
	strncpy(cfg.dst_dir, DIST_DIR, MAX_PATH - 1);

	if (config_load_global(&cfg) != 0) { config_free(&cfg); return 1; }

	char pwd[MAX_PATH];
	if (!getcwd(pwd, sizeof(pwd))) { perror("getcwd"); config_free(&cfg); return 1; }
	if (config_load_local(&cfg, pwd) != 0) { config_free(&cfg); return 1; }

	int build_mode = 0;
	if (argc >= 2)
	{
		if (strcmp(argv[1], "build") == 0)
			build_mode = 1;
		else
		{
			free(cfg.list_file);
			cfg.list_file = strdup(argv[1]);
			if (!cfg.list_file) { config_free(&cfg); return 1; }
		}
	}

	printf("dist : %s\n", cfg.dst_dir);

	int ret = process_files(&cfg, pwd);

	char abs_dist[MAX_PATH * 2];
	snprintf(abs_dist, sizeof(abs_dist), "%s/%s", pwd, cfg.dst_dir);
	if (ret == 0) printf("done : %s\n", abs_dist);

	if (ret == 0 && build_mode)
		ret = build_project(&cfg, pwd);

	config_free(&cfg);
	return ret;
}
