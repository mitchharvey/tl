#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
	if (argc < 2) {
		printf("USAGE: %s FILE [output width] [skip bytes]\n", argv[0]);
		return 1;
	}
	FILE *f = fopen(argv[1], "r");
	fseek(f, 0L, SEEK_END);
	int fsize = ftell(f);
	rewind(f);
	int chunk = 1;
	if (argc > 2 && atoi(argv[2]) > 0) {
		chunk = atoi(argv[2]);
	} else {
		while ((chunk) * (chunk) < fsize) {
			chunk++;
		}
	}
	if (argc > 3 && atoi(argv[3]) > 0) {
		fseek(f, atoi(argv[3]), SEEK_CUR);
	}
	char line[chunk];
	int amt = chunk;
	while (amt != 0) {
		amt = fread(line, 1, chunk, f);
		for (int i = 0; i < amt; i++) {
			if (getenv("CLASSIC_COLORS") != NULL) {
				int fg = (line[i] & 0x7);
				int bg = ((line[i] >> 4) & 0x7);
				if (fg == bg) {
					fg = (fg + 1) % 8;
				}
				printf("\033[0;%d;%dm%02x", 30 + fg, 40 + bg, line[i] & 0xFF);
			} else {
				int fg = line[i] % 216;
				int bg = (fg + 108) % 216;
				printf("\033[38;5%dm\033[48;5;%dm%02x", fg + 16, bg + 16, line[i] & 0xFF);
			}
		}
		printf("\033[0m\n");
	}
	printf("\033[0m");
	return 0;
}
