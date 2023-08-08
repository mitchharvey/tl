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

	printf("version %d; subl %d; strl %d; msz %d; ml %d\n", version, msublen, mstrlen, msize, mlen);
}

void addItem(const char *sub, const char *str, FILE *tlfile)
{
	unsigned char status = 0x01;
	unsigned long long epoch = time(NULL);
	unsigned char random = randbyte();
	unsigned char m[msublen + mstrlen];
	for (int i = 0; i < msublen + mstrlen; i++) {
		m[i] = 0;
	}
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
		unsigned char xbyte = 0x00;
		//for (int j = idx - 1; j >= 9; j--) {
			xbyte ^= dm[idx-1];
			printf("xb ^ %02x = %02x\n", dm[idx-1], xbyte);
		//}
		printf("fxb: %c (%02x) ^ %02x = %02x\n", m[i], m[i], xbyte, m[i] ^ xbyte);
		dm[idx] = m[i] ^ xbyte ^ idx;
	}

	printf("s%d; e%llu; r%02x; %s;;; %s\n", status, epoch, random, m, m + msublen);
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

	// unsigned char msub[msublen];
	// unsigned char mstr[mstrlen];
	unsigned char dm[msublen + mstrlen];

	for (int i = 0; i < msublen + mstrlen; i++) {
		int idx = i + 10;
		unsigned char xbyte = 0x00;
		//for (int j = idx - 1; j >= 9; j--) {
			xbyte ^= m[idx-1];
		//}
		// printf("fxb: %c (%02x) ^ %02x = %02x\n", m[idx], m[idx], xbyte, m[idx] ^ xbyte);
		dm[i] = m[idx] ^ xbyte ^ idx;
	}

	printf("s%d; e%llu; r%02x; %s;;; %s\n", status, epoch, random, dm, dm + msublen);
}

int main(int argc, char *argv[])
{
	int ec = 0;
	FILE *tlfile = fopen(filename, "a+");
	initDbFile(tlfile);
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
