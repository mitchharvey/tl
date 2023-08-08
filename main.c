#include <stdio.h>
#include <bsd/stdlib.h>
#include <time.h>
#include <string.h>

const char *filename = ".tl";
unsigned char version = 1;
unsigned char msublen = 20;
unsigned char mstrlen = 50;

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
	unsigned char msub[msublen];
	unsigned char mstr[mstrlen];

	for (int i = 0; i < msublen; i++) {
		msub[i] = 0;
	}
	memcpy(msub, sub, strnlen(sub, msublen));
	for (int i = 0; i < mstrlen; i++) {
		mstr[i] = 0;
	}
	memcpy(mstr, str, strnlen(str, mstrlen));

	unsigned char m[msize];
	m[0] = status;
	for (int i = 0; i < 8; i++) {
		int byte = epoch >> (i * 8) & 0xFF;
		printf("%d: %02x\n", i, byte);
		m[i + 1] = byte;
	}
	m[9] = random;
	for (int i = 0; i < msublen; i++) {
		int idx = i + 9;
		m[idx] = m[idx - 1] ^ msub[i];
	}
	for (int i = 0; i < mstrlen; i++) {
		int idx = i + 9 + msublen;
		m[idx] = m[idx - 1] ^ mstr[i];
	}

	printf("s%d; e%llu; r%02x; %s;;; %s\n", status, epoch, random, msub, mstr);
	fwrite(m, msize, 1, tlfile);
}

void readItem(FILE *tlfile)
{
	unsigned char m[msize];
	fread(m, msize, 1, tlfile);

	unsigned char status = m[0];
	unsigned long long epoch = 0x00;
	for (int i = 0; i < 8; i++) {
		int byte = m[i + 1] << (i * 8);
		printf("%d: %02x\n", i, byte);
		epoch += byte;
	}
	unsigned char random = m[9];

	unsigned char msub[msublen];
	unsigned char mstr[mstrlen];

	for (int i = 0; i < msublen; i++) {
		int idx = i + 9;
		msub[i] = m[idx] ^ m[idx - 1];
	}
	for (int i = 0; i < mstrlen; i++) {
		int idx = i + 9 + msublen;
		mstr[i] = m[idx] ^ m[idx - 1];
	}

	printf("s%d; e%llu; r%02x; %s;;; %s\n", status, epoch, random, msub, mstr);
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
