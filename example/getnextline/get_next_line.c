#include "get_next_line.h"
#include <unistd.h>
#include <stdlib.h>

char    *get_next_line(int fd)
{
	(void)fd;
	return (NULL);
}

//-- /*
#include <fcntl.h>
#include <stdio.h>
int main(void)
{
	int fd = open("test.txt", O_RDONLY);
	char *line = get_next_line(fd);
	printf("%s", line);
	free(line);
	close(fd);
	return (0);
}
//-- */
