#include <stdio.h>
#include <stdlib.h>
#include <math.h>

int main(int argc, char *argv[])
{
	if (argc < 2) {
		printf("USAGE: %s FILE [skip bytes]\n", argv[0]);
		return 1;
	}
	FILE *f = fopen(argv[1], "r");
	fseek(f, 0L, SEEK_END);
	int fsize = ftell(f);
	rewind(f);
	if (argc > 2) {
		fseek(f, atoi(argv[2]), SEEK_CUR);
		fsize -= atoi(argv[2]);
	}
	int counts[256] = { 0 };
	while (1) {
		unsigned char c = fgetc(f);
		if (feof(f)) {
			break;
		}
		counts[c]++;
	}
	double entropy = 0;
	for (int i = 0; i < 256; i++) {
		double p = (double)counts[i] / (double)fsize;
		if (p > 0) {
			entropy -= p * log2(p);
		}
	}
	printf("%f\n", entropy / 8);
	return 0;
}
