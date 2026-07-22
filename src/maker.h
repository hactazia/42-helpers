#ifndef MAKER_H
#define MAKER_H

#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>

#define DIST_DIR "dist"
#define CONF_NAME ".42conf"
#define GLOBAL_CONF_PATH_1 ".42config"
#define MAX_EXTS 32
#define MAX_IGNORE 32
#define MAX_EXCLUDE 128
#define MAX_RUNS 32
#define MAX_PATH 4096
#define MAX_LINE 4096

typedef struct {
	char *exts[MAX_EXTS];
	int ext_count;
	char *ignore_dirs[MAX_IGNORE];
	int ignore_count;
	char *exclude_files[MAX_EXCLUDE];
	int exclude_count;
	char *runs[MAX_RUNS];
	int run_modes[MAX_RUNS];
	int run_count;
	char *list_file;
	char dst_dir[MAX_PATH];
	char cc[MAX_PATH];
	char cflags[MAX_PATH];
	char bin_name[MAX_PATH];
	char brunout_dir[MAX_PATH];
	char attend_file[MAX_PATH];
} Config;

int config_load_global(Config *cfg);
int config_load_local(Config *cfg, const char *pwd);
void config_free(Config *cfg);
int is_allowed_ext(const Config *cfg, const char *file);
int is_ignored_dir(const Config *cfg, const char *path);
int is_excluded_file(const Config *cfg, const char *name);
int should_strip_comments(const Config *cfg);
int process_files(const Config *cfg, const char *base_dir);
int copy_and_strip(const char *src, const char *dst, int strip);
int build_project(const Config *cfg, const char *base_dir);

int is_blank_line(const char *s);
int is_slash4_line(const char *s);
int is_uncomment_line(const char *s);
void strip_lines(char *lines[], int cap);
void uncomment_lines(char *lines[], int cap);
void comment_block_lines(char *lines[], int cap);
const char *abs_to_rel(const char *abs, const char *pwd);

#endif
