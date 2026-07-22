#include "maker.h"
#include "colors.h"
#include <time.h>

static int run_live(const char *cmd, const char *log_path, const char *color, const char *prefix)
{
	FILE *p = popen(cmd, "r");
	if (!p) return -1;
	FILE *logf = fopen(log_path, "w");
	char buf[MAX_LINE];
	int total = 0;
	char last_written = 0;
	while (fgets(buf, sizeof(buf), p))
	{
		if (color) printf("%s%s%s", color, prefix, C_RESET);
		printf("%s", buf);
		if (logf) { fputs(buf, logf); total += strlen(buf); }
		size_t l = strlen(buf);
		if (l > 0) last_written = buf[l - 1];
	}
	int ret = pclose(p);
	if (logf)
	{
		if (total > 0 && last_written != '\n')
			printf("\n");
		else if (total == 0)
			printf(C_GREY "(nothing)" C_RESET "\n");
		fclose(logf);
	}
	return WIFEXITED(ret) ? WEXITSTATUS(ret) : 1;
}

static void collect_c(const char *dir, char *buf, size_t *len, const Config *cfg)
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
			if (strcmp(de->d_name, cfg->dst_dir) == 0) continue;
			collect_c(path, buf, len, cfg);
		}
		else if (de->d_type == DT_REG)
		{
			if (is_excluded_file(cfg, de->d_name)) continue;
			if (is_allowed_ext(cfg, de->d_name))
			{
				int add = snprintf(buf + *len, MAX_PATH * 32 - *len, " %s", path);
				if (add > 0) *len += add;
			}
		}
	}
	closedir(d);
}

int main(void)
{
	time_t start = time(NULL);

	Config cfg;
	memset(&cfg, 0, sizeof(cfg));
	strncpy(cfg.dst_dir, DIST_DIR, MAX_PATH - 1);

	config_load_global(&cfg);

	char pwd[MAX_PATH];
	if (!getcwd(pwd, sizeof(pwd))) { perror("getcwd"); config_free(&cfg); return 1; }
	config_load_local(&cfg, pwd);

	const char *outdir = cfg.brunout_dir[0] ? cfg.brunout_dir : ".out";
	char outpath[MAX_PATH * 2];
	snprintf(outpath, sizeof(outpath), "%s/%s", pwd, outdir);
	mkdir(outpath, 0755);

	printf(C_PINK "\n");
	printf(C_PINK "      :::::::::  :::::::::  :::    ::: ::::    ::: \n");
	printf(C_PINK "     :+:    :+: :+:    :+: :+:    :+: :+:+:   :+:  \n");
	printf(C_PINK "    +:+    +:+ +:+    +:+ +:+    +:+ :+:+:+  +:+   \n");
	printf(C_PINK "   +#++:++#+  +#++:++#:  +#+    +:+ +#+ +:+ +#+    \n");
	printf(C_PINK "  +#+    +#+ +#+    +#+ +#+    +#+ +#+  +#+#+#     \n");
	printf(C_PINK " #+#    #+# #+#    #+# #+#    #+# #+#   #+#+#      \n");
	printf(C_PINK "#########  ###    ###  ########  ###    ####       \n");
	printf(C_RESET);
	printf(C_BLUE "brun " C_RESET "build & run v1.0\n");
	printf("\n");

	char files[MAX_PATH * 32];
	files[0] = 0;
	size_t len = 0;
	collect_c(pwd, files, &len, &cfg);

	if (len == 0) { fprintf(stderr, C_RED "no .c files found" C_RESET "\n"); config_free(&cfg); return 1; }

	printf(C_GREEN " Generating build...\n" C_RESET);
	printf("\n");

	int checks = 0;
	int passed = 0;
	int last_ok = 1;

	for (int i = 0; i < cfg.run_count; i++)
	{
		int mode = cfg.run_modes[i];
		int is_any = (mode == 2);

		printf(C_GREY "  [%d] " C_RESET "%s\n", i + 1, cfg.runs[i]);

		char run_cmd[MAX_PATH * 4];
		char run_log[MAX_PATH * 2];
		snprintf(run_log, sizeof(run_log), "%s/run_%d.log", outpath, i);
		snprintf(run_cmd, sizeof(run_cmd), "%s >%s 2>&1", cfg.runs[i], run_log);
		int r = system(run_cmd);

		FILE *lf = fopen(run_log, "r");
		if (lf)
		{
			char lbuf[MAX_LINE];
			while (fgets(lbuf, sizeof(lbuf), lf))
				printf(C_GREY "%s" C_RESET, lbuf);
			fclose(lf);
		}

		if (r == 0)
			printf(C_BG_GREEN C_BLACK C_BOLD " PASS " C_RESET C_PURPLE " %s" C_RESET "\n", cfg.runs[i]);
		else if (is_any)
			printf(C_BG_RED C_BOLD " FAIL " C_RESET C_PURPLE " %s" C_RESET C_GREY " (ignored)" C_RESET "\n", cfg.runs[i]);
		else
			printf(C_BG_RED C_BOLD " FAIL " C_RESET C_PURPLE " %s" C_RESET "\n", cfg.runs[i]);
		printf("\n");

		if (is_any) continue;

		checks++;
		if (r == 0) passed++;

		if (mode == 1 && last_ok) continue;
		if (mode == 0 && r != 0)
		{
			fprintf(stderr, C_RED "stopped" C_RESET "\n");
			config_free(&cfg);
			return r;
		}
		last_ok = (r == 0);
	}

	const char *cc = cfg.cc[0] ? cfg.cc : "cc";
	const char *cflags = cfg.cflags[0] ? cfg.cflags : "-Wall -Werror -Wextra";

	char bin[MAX_PATH * 2];
	if (cfg.bin_name[0])
		snprintf(bin, sizeof(bin), "%s/%s", outpath, cfg.bin_name);
	else
		snprintf(bin, sizeof(bin), "%s/bin", outpath);

	char cmd[MAX_PATH * 32 + 1024];
	char logfile[MAX_PATH * 2];
	snprintf(logfile, sizeof(logfile), "%s/build.log", outpath);
	snprintf(cmd, sizeof(cmd), "%s %s%s -o %s 2>%s", cc, cflags, files, bin, logfile);

	checks++;
	printf(C_GREY "  [%d] " C_RESET "build\n", checks);
	int build_ret = system(cmd);

	FILE *lf = fopen(logfile, "r");
	if (lf)
	{
		char lbuf[MAX_LINE];
		while (fgets(lbuf, sizeof(lbuf), lf))
			printf(C_GREY "%s" C_RESET, lbuf);
		fclose(lf);
	}

	if (build_ret == 0)
	{
		passed++;
		printf(C_BG_GREEN C_BLACK C_BOLD " PASS " C_RESET C_PURPLE " build" C_RESET "\n");
	}
	else
	{
		printf(C_BG_RED C_BOLD " FAIL " C_RESET C_PURPLE " build" C_RESET "\n");
	}
	printf("\n");

	if (build_ret == 0)
	{
		checks++;
		printf(C_GREY "  [%d] " C_RESET "run\n", checks);
		char run_log[MAX_PATH * 2];
		snprintf(run_log, sizeof(run_log), "%s/run_bin.log", outpath);
		int run_ret = run_live(bin, run_log, NULL, "");
		if (run_ret == 0)
		{
			passed++;
			printf(C_BG_GREEN C_BLACK C_BOLD " PASS " C_RESET C_PURPLE " run" C_RESET "\n");
		}
		else
		{
			printf(C_BG_RED C_BOLD " FAIL " C_RESET C_PURPLE " run" C_RESET "\n");
		}
		printf("\n");

		const char *attend = cfg.attend_file[0] ? cfg.attend_file : ".attended";
		char attend_path[MAX_PATH * 2];
		snprintf(attend_path, sizeof(attend_path), "%s/%s", pwd, attend);
		if (access(attend_path, R_OK) == 0)
		{
			checks++;
			printf(C_GREY "  [%d] " C_RESET "output check (%s)\n", checks, attend);
			char diff_cmd[MAX_PATH * 4];
			snprintf(diff_cmd, sizeof(diff_cmd), "diff -q %s %s > /dev/null 2>&1", run_log, attend_path);
			int diff_ret = system(diff_cmd);
			if (diff_ret == 0)
			{
				passed++;
				printf(C_BG_GREEN C_BLACK C_BOLD " PASS " C_RESET C_PURPLE " output matches" C_RESET "\n");
			}
			else
			{
				printf(C_BG_RED C_BOLD " FAIL " C_RESET C_PURPLE " output differs" C_RESET "\n");
				char diff_full[MAX_PATH * 4];
				snprintf(diff_full, sizeof(diff_full), "diff %s %s 2>&1", run_log, attend_path);
				FILE *dp = popen(diff_full, "r");
				if (dp)
				{
					char dbuf[MAX_LINE];
					while (fgets(dbuf, sizeof(dbuf), dp))
						printf(C_GREY "%s" C_RESET, dbuf);
					pclose(dp);
				}
			}
			printf("\n");
		}
	}

	int elapsed = (int)(time(NULL) - start);
	printf(C_PURPLE "-----------------------------------" C_RESET "\n");
	printf("\n");
	if (passed == checks)
		printf(C_GREEN "Status:        passed" C_RESET "\n");
	else
		printf(C_RED "Status:        FAILED" C_RESET "\n");
	printf(C_GREY "Run completed. " C_PINK "Total elapsed time: %ds" C_RESET ".\n", elapsed);
	printf("\n");

	config_free(&cfg);
	return (passed == checks) ? 0 : 1;
}
