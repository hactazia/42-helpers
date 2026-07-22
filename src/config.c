#include "maker.h"

static char *trim(char *s)
{
	while (*s == ' ' || *s == '\t') s++;
	char *end = s + strlen(s) - 1;
	while (end > s && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) end--;
	*(end + 1) = 0;
	return s;
}

static void remove_ext(Config *cfg, const char *val)
{
	for (int i = 0; i < cfg->ext_count; i++)
	{
		if (strcmp(cfg->exts[i], val) == 0)
		{
			free(cfg->exts[i]);
			cfg->exts[i] = cfg->exts[cfg->ext_count - 1];
			cfg->ext_count--;
			return;
		}
	}
}

static void remove_ignore(Config *cfg, const char *val)
{
	for (int i = 0; i < cfg->ignore_count; i++)
	{
		if (strcmp(cfg->ignore_dirs[i], val) == 0)
		{
			free(cfg->ignore_dirs[i]);
			cfg->ignore_dirs[i] = cfg->ignore_dirs[cfg->ignore_count - 1];
			cfg->ignore_count--;
			return;
		}
	}
}

static void remove_exclude(Config *cfg, const char *val)
{
	for (int i = 0; i < cfg->exclude_count; i++)
	{
		if (strcmp(cfg->exclude_files[i], val) == 0)
		{
			free(cfg->exclude_files[i]);
			cfg->exclude_files[i] = cfg->exclude_files[cfg->exclude_count - 1];
			cfg->exclude_count--;
			return;
		}
	}
}

static int parse_line(Config *cfg, char *line)
{
	line = trim(line);
	if (*line == 0 || *line == '#') return 0;

	int remove = 0;
	if (*line == '!')
	{
		remove = 1;
		line++;
		while (*line == ' ' || *line == '\t') line++;
	}

	if (strncmp(line, "ext=", 4) == 0)
	{
		if (remove) { remove_ext(cfg, line + 4); return 0; }
		if (cfg->ext_count >= MAX_EXTS) return 0;
		cfg->exts[cfg->ext_count] = strdup(line + 4);
		if (!cfg->exts[cfg->ext_count]) return -1;
		cfg->ext_count++;
	}
	else if (strncmp(line, "ignore=", 7) == 0)
	{
		if (remove) { remove_ignore(cfg, line + 7); return 0; }
		if (cfg->ignore_count >= MAX_IGNORE) return 0;
		cfg->ignore_dirs[cfg->ignore_count] = strdup(line + 7);
		if (!cfg->ignore_dirs[cfg->ignore_count]) return -1;
		cfg->ignore_count++;
	}
	else if (strncmp(line, "exclude=", 8) == 0)
	{
		if (remove) { remove_exclude(cfg, line + 8); return 0; }
		if (cfg->exclude_count >= MAX_EXCLUDE) return 0;
		cfg->exclude_files[cfg->exclude_count] = strdup(line + 8);
		if (!cfg->exclude_files[cfg->exclude_count]) return -1;
		cfg->exclude_count++;
	}
	else if (strncmp(line, "list=", 5) == 0)
	{
		if (remove) { free(cfg->list_file); cfg->list_file = NULL; return 0; }
		free(cfg->list_file);
		cfg->list_file = strdup(line + 5);
		if (!cfg->list_file) return -1;
	}
	else if (strncmp(line, "dist=", 5) == 0)
	{
		if (remove) return 0;
		strncpy(cfg->dst_dir, line + 5, MAX_PATH - 1);
		cfg->dst_dir[MAX_PATH - 1] = 0;
	}
	else if (strncmp(line, "cc=", 3) == 0)
	{
		if (remove) { cfg->cc[0] = 0; return 0; }
		strncpy(cfg->cc, line + 3, MAX_PATH - 1);
		cfg->cc[MAX_PATH - 1] = 0;
	}
	else if (strncmp(line, "cflags=", 7) == 0)
	{
		if (remove) { cfg->cflags[0] = 0; return 0; }
		strncpy(cfg->cflags, line + 7, MAX_PATH - 1);
		cfg->cflags[MAX_PATH - 1] = 0;
	}
	else if (strncmp(line, "bin=", 4) == 0)
	{
		if (remove) { cfg->bin_name[0] = 0; return 0; }
		strncpy(cfg->bin_name, line + 4, MAX_PATH - 1);
		cfg->bin_name[MAX_PATH - 1] = 0;
	}
	else if (strncmp(line, "brunout=", 8) == 0)
	{
		if (remove) { cfg->brunout_dir[0] = 0; return 0; }
		strncpy(cfg->brunout_dir, line + 8, MAX_PATH - 1);
		cfg->brunout_dir[MAX_PATH - 1] = 0;
	}
	else if (strncmp(line, "attend=", 7) == 0)
	{
		if (remove) { cfg->attend_file[0] = 0; return 0; }
		strncpy(cfg->attend_file, line + 7, MAX_PATH - 1);
		cfg->attend_file[MAX_PATH - 1] = 0;
	}
	else if (strncmp(line, "run=", 4) == 0)
	{
		if (remove) return 0;
		if (cfg->run_count >= MAX_RUNS) return 0;
		cfg->runs[cfg->run_count] = strdup(line + 4);
		if (!cfg->runs[cfg->run_count]) return -1;
		cfg->run_modes[cfg->run_count] = 0;
		cfg->run_count++;
	}
	else if (strncmp(line, "run_ok=", 7) == 0)
	{
		if (remove) return 0;
		if (cfg->run_count >= MAX_RUNS) return 0;
		cfg->runs[cfg->run_count] = strdup(line + 7);
		if (!cfg->runs[cfg->run_count]) return -1;
		cfg->run_modes[cfg->run_count] = 1;
		cfg->run_count++;
	}
	else if (strncmp(line, "run_any=", 8) == 0)
	{
		if (remove) return 0;
		if (cfg->run_count >= MAX_RUNS) return 0;
		cfg->runs[cfg->run_count] = strdup(line + 8);
		if (!cfg->runs[cfg->run_count]) return -1;
		cfg->run_modes[cfg->run_count] = 2;
		cfg->run_count++;
	}
	return 0;
}

static int load_conf_file(Config *cfg, const char *path)
{
	FILE *f = fopen(path, "r");
	if (!f) return -1;
	char buf[MAX_LINE];
	while (fgets(buf, sizeof(buf), f))
	{
		if (parse_line(cfg, buf) != 0) { fclose(f); return -1; }
	}
	fclose(f);
	return 0;
}

int config_load_global(Config *cfg)
{
	char path[MAX_PATH];
	const char *home = getenv("HOME");
	if (!home) return 0;
	snprintf(path, sizeof(path), "%s/%s", home, GLOBAL_CONF_PATH_1);
	if (access(path, R_OK) == 0)
		return load_conf_file(cfg, path);
	return 0;
}

int config_load_local(Config *cfg, const char *pwd)
{
	char current[MAX_PATH];
	strncpy(current, pwd, MAX_PATH - 1);
	current[MAX_PATH - 1] = 0;
	while (1)
	{
		char path[MAX_PATH + 64];
		snprintf(path, sizeof(path), "%s/%s", current, CONF_NAME);
		if (access(path, R_OK) == 0)
		{
			char tmp[MAX_PATH];
			strncpy(tmp, cfg->dst_dir, MAX_PATH);
			tmp[MAX_PATH - 1] = 0;
			if (load_conf_file(cfg, path) != 0) return -1;
		}
		if (strcmp(current, "/") == 0) break;
		char *slash = strrchr(current, '/');
		if (!slash) break;
		if (slash == current)
			current[1] = 0;
		else
			*slash = 0;
	}
	return 0;
}

void config_free(Config *cfg)
{
	for (int i = 0; i < cfg->ext_count; i++) free(cfg->exts[i]);
	for (int i = 0; i < cfg->ignore_count; i++) free(cfg->ignore_dirs[i]);
	for (int i = 0; i < cfg->exclude_count; i++) free(cfg->exclude_files[i]);
	for (int i = 0; i < cfg->run_count; i++) free(cfg->runs[i]);
	free(cfg->list_file);
}

int is_allowed_ext(const Config *cfg, const char *file)
{
	const char *dot = strrchr(file, '.');
	if (!dot || dot == file) return 0;
	dot++;
	if (cfg->ext_count == 0) return 1;
	for (int i = 0; i < cfg->ext_count; i++)
		if (strcmp(dot, cfg->exts[i]) == 0) return 1;
	return 0;
}

int is_ignored_dir(const Config *cfg, const char *path)
{
	for (int i = 0; i < cfg->ignore_count; i++)
		if (strcmp(path, cfg->ignore_dirs[i]) == 0) return 1;
	return 0;
}

int should_strip_comments(const Config *cfg)
{
	(void)cfg;
	return 1;
}

int is_excluded_file(const Config *cfg, const char *name)
{
	for (int i = 0; i < cfg->exclude_count; i++)
		if (strcmp(name, cfg->exclude_files[i]) == 0)
			return 1;
	return 0;
}
