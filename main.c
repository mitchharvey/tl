#include <stdio.h>
#include <bsd/stdlib.h>
#include <time.h>
#include <string.h>

const char *filename = ".tl";
unsigned char version = 1;
unsigned char msublen = 10;
unsigned char mstrlen = 10;

unsigned int mlen;
unsigned int msize;

unsigned char randbyte()
{
	return arc4random() & 0xFF;
}

unsigned char xorshift8(unsigned char in)
{
	unsigned char out = in;
	out ^= out << 5;
	out ^= out >> 7;
	out ^= out << 3;
	return out;
}

void initDbFile(FILE *tlfile)
{
	fseek(tlfile, 0L, SEEK_END);
	int fsize = ftell(tlfile);
	rewind(tlfile);
	if (fsize == 0) {
		unsigned char fheaderbuf[] = { version, msublen, mstrlen };
		fwrite(fheaderbuf, 1, 3, tlfile);
		// size = 1 byte header + 8 byte timestamp + 1 byte random + N sublen + S strlen
		msize = 10 + msublen + mstrlen;
		// file header is 3 bytes
		mlen = 0;
	} else {
		unsigned char fheaderbuf[3];
		fread(fheaderbuf, 1, 3, tlfile);
		version = fheaderbuf[0];
		msublen = fheaderbuf[1];
		mstrlen = fheaderbuf[2];
		// size = 1 byte header + 8 byte timestamp + 1 byte random + N sublen + S strlen
		msize = 10 + msublen + mstrlen;
		// file header is 3 bytes
		mlen = (fsize - 3) / msize;
	}

	printf("version %d; subl %d; strl %d; msz %d; ml %d\n", version,
	       msublen, mstrlen, msize, mlen);
}

void addItem(const char *sub, const char *str, FILE *tlfile)
{
	unsigned char status = 0x01;
	unsigned long long epoch = time(NULL);
	unsigned char random = randbyte();
	unsigned char m[msublen + mstrlen];
	memset(m, 0, msublen + mstrlen);
	memcpy(m, sub, strnlen(sub, msublen));
	memcpy(m + msublen, str, strnlen(str, mstrlen));

	unsigned char dm[msize];
	dm[0] = status;
	for (int i = 0; i < 8; i++) {
		dm[i + 1] = epoch >> (i * 8) & 0xFF;
	}
	dm[9] = random;
	for (int i = 0; i < msublen + mstrlen; i++) {
		int idx = i + 10;
		dm[idx] = m[i] ^ dm[idx - 1] ^ idx;
	}

	printf("s%d; e%llu; r%02x; %s;;; %s\n", status, epoch, random, m,
	       m + msublen);
	fwrite(dm, msize, 1, tlfile);
}

void readItem(FILE *tlfile)
{
	unsigned char m[msize];
	fread(m, msize, 1, tlfile);

	unsigned char status = m[0];
	unsigned long long epoch = 0x00;
	for (int i = 0; i < 8; i++) {
		epoch += m[i + 1] << (i * 8);
	}
	unsigned char random = m[9];
	unsigned char dm[msublen + mstrlen];

	for (int i = 0; i < msublen + mstrlen; i++) {
		int idx = i + 10;
		dm[i] = m[idx] ^ m[idx - 1] ^ idx;
	}

	printf("s%d; e%llu; r%02x; %s;;; %s\n", status, epoch, random, dm,
	       dm + msublen);
}

int main(int argc, char *argv[])
{
	/*int buckets[256] = { 0 };
	for (int i = 0; i < 256; i++)
	{
		buckets[xorshift8(i)]++;
	}
	for (int i = 0; i < 256; i++) {
		if (buckets[i] > 0) {
			printf("%d -> %d: %d\n", i, xorshift8(i), buckets[i]);
		}
	}
	printf("%d\n", xorshift8(atoi(argv[1])));
	return 0;*/

	int ec = 0;
	FILE *tlfile = fopen(filename, "a+");
	initDbFile(tlfile);

	struct msg {
		unsigned char status;
		unsigned long long epoch;
		unsigned char random;
		unsigned char subject[msublen];
		unsigned char message[mstrlen];
	};

	if (argc == 1) {
		for (int i = 0; i < mlen; i++) {
			readItem(tlfile);
		}
	} else if (argc >= 3) {
		addItem(argv[1], argv[2], tlfile);
	} else {
		ec = 1;
	}
	return ec;
}
