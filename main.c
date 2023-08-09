#include <stdio.h>
#include <bsd/stdlib.h>
#include <time.h>
#include <string.h>

const char *filename = ".tl";
unsigned char version = 1;
unsigned char msublen = 10;
unsigned char mstrlen = 10;
unsigned char headerlen = 3;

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

	printf("version %d; subl %d; strl %d; msz %d; ml %d\n", version, msublen, mstrlen, msize, mlen);
}

void addItem(const char *subject, const char *message, FILE *tlfile)
{
	unsigned char m[msize];
	int idx = 0;
	unsigned char random = randbyte();
	m[idx++] = random;
	unsigned char status = 0x01;
	m[idx++] = status;
	unsigned long long epoch = time(NULL);
	for (int i = 0; i < 8; i++) {
		m[idx++] = epoch >> (i * 8) & 0xFF;
	}
	memset(m + idx, 0, msublen + mstrlen);
	memcpy(m + idx, subject, strnlen(subject, msublen));
	idx += msublen;
	memcpy(m + idx, message, strnlen(message, mstrlen));
	idx += mstrlen;

	for (int i = 1; i < msize; i++) {
		//printf("%02x ^ %02x = %02x\n", m[i], m[i - 1], m[i] ^ m[i - 1]);
		m[i] = m[i] ^ m[i - 1] ^ xorshift8(i);
	}

	printf("s%d; e%llu; r%02x; %s;;; %s\n", status, epoch, random, subject, message);
	fwrite(m, msize, 1, tlfile);
}

void readItem(FILE *tlfile)
{
	unsigned char m[msize];
	int idx = 0;
	fread(m, msize, 1, tlfile);

	for (int i = msize; i >= 1; i--) {
		//printf("%02x ^ %02x = %02x\n", m[i], m[i - 1], m[i] ^ m[i - 1]);
		m[i] = m[i] ^ m[i - 1] ^ xorshift8(i);
	}

	unsigned char random = m[idx++];
	unsigned char status = m[idx++];
	unsigned long long epoch = 0x00;
	for (int i = 0; i < 8; i++) {
		epoch += m[idx++] << (i * 8);
	}
	unsigned char subject[msublen + 1]; // add space for null byte
	memcpy(subject, m + idx, msublen);
	subject[msublen] = 0; // set null byte
	idx += msublen;
	unsigned char message[mstrlen + 1];
	memcpy(message, m + idx, mstrlen);
	subject[mstrlen] = 0;
	idx += mstrlen;

	printf("s%d; e%llu; r%02x; %s;;; %s\n", status, epoch, random, subject, message);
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
