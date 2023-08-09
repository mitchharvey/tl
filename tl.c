#include <stdio.h>
#include <bsd/stdlib.h>
#include <time.h>
#include <string.h>
#include <stdbool.h>

//defaults
const char *filename = ".tl";
unsigned char version = 1;
unsigned char subjectlen = 10;
unsigned char messagelen = 10;
unsigned char headerlen = 3;
int itemsize;
int itemnum;
unsigned long long current_epoch;
bool SUBJECT_FLAG = false;
bool INCLUDE_ALL_FLAG = false;
bool COMPLETE_FLAG = false;
bool VERBOSE_FLAG = false;
bool MORE_FLAGS = true;
FILE *tlfile;

const char *NORMAL = "\033[0m";
const char *BOLD = "\033[1m";
const char *DIM = "\033[2m";
const char *ITALIC = "\033[3m";
const char *STRIKE = "\033[9m";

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

void initDbFile()
{
	fseek(tlfile, 0L, SEEK_END);
	int fsize = ftell(tlfile);
	rewind(tlfile);
	if (fsize == 0) {
		unsigned char fheaderbuf[] = { version, subjectlen, messagelen };
		fwrite(fheaderbuf, 1, 3, tlfile);
		// size = 1 byte status + 8 byte timestamp + N byte subject + S byte message + 1 byte random
		version = 1;
		subjectlen = subjectlen;
		messagelen = messagelen;
		itemsize = 9 + subjectlen + messagelen + 1;
		itemnum = 0;
	} else {
		unsigned char fheaderbuf[3];
		fread(fheaderbuf, 1, 3, tlfile);
		version = fheaderbuf[0];
		subjectlen = fheaderbuf[1];
		messagelen = fheaderbuf[2];
		itemsize = 9 + subjectlen + messagelen + 1;
		// file header is 3 bytes
		itemnum = (fsize - 3) / itemsize;
	}
}

void addItem(const char *subject, const char *message)
{
	unsigned char m[itemsize];
	int idx = 0;
	unsigned char status = 0x00;
	m[idx++] = status;
	for (int i = 0; i < 8; i++) {
		m[idx++] = current_epoch >> (i * 8) & 0xFF;
	}
	memset(m + idx, 0, subjectlen + messagelen);
	memcpy(m + idx, subject, strnlen(subject, subjectlen));
	idx += subjectlen;
	memcpy(m + idx, message, strnlen(message, messagelen));
	idx += messagelen;

	// we obfuscate from end -> beginning,
	// then we can reverse from start first when reading,
	// enabling to quickly filter by status without reversing the whole item
	m[itemsize] = randbyte(); //m[itemsize] ^ randbyte() ^ xorshift8(itemsize);

	for (int i = itemsize - 1; i >= 0; i--) {
		//printf("%02x ^ %02x = %02x\n", m[i], m[i - 1], m[i] ^ m[i - 1]);
		m[i] = m[i] ^ m[i + 1] ^ xorshift8(i);
	}
	if (VERBOSE_FLAG)
		printf("s%d;e%llu;%s;;;%s\n", status, current_epoch, subject, message);
	fwrite(m, itemsize, 1, tlfile);
}

void readItem(int index)
{
	unsigned char m[itemsize];
	int idx = 0;
	fread(m, itemsize, 1, tlfile);

	for (int i = 0; i < itemsize; i++) {
		//printf("%02x ^ %02x = %02x\n", m[i], m[i - 1], m[i] ^ m[i - 1]);
		m[i] = m[i] ^ m[i + 1] ^ xorshift8(i);
	}

	unsigned char status = m[idx++];
	unsigned long long epoch = 0x00;
	for (int i = 0; i < 8; i++) {
		epoch += m[idx++] << (i * 8);
	}
	unsigned char subject[subjectlen + 1]; // add space for null byte
	memcpy(subject, m + idx, subjectlen);
	subject[subjectlen] = 0; // set null byte
	idx += subjectlen;
	unsigned char message[messagelen + 1];
	memcpy(message, m + idx, messagelen);
	message[messagelen] = 0;
	idx += messagelen;

	if (VERBOSE_FLAG)
		printf("s%d;e%llu;%s;;;%s\n", status, epoch, subject, message);

	// Filter out
	if (!INCLUDE_ALL_FLAG && status != 0x00)
		return;

	char timestr[10];
	char *timefmtstr;
	time_t epochdiff = current_epoch - epoch;
	// time_t epochtime = localtime(epoch);
	if (epochdiff < 60) { // < day
		timefmtstr = "%-Ss";
	} else if (epochdiff < 60 * 60) { // < hour
		timefmtstr = "%-Mm";
	} else if (epochdiff < 60 * 60 * 24) { // < day
		timefmtstr = "%-Hh";
	} else if (epochdiff < 60 * 60 * 24 * 30) { // < month
		timefmtstr = "%dd";
	} else if (epochdiff < 60 * 60 * 24 * 365) { // < year
		epochdiff /= 7;
		timefmtstr = "%dw"; //TODO: see if weeks ago works
	} else {
		timefmtstr = "%Y-%m-%d";
	}
	strftime(timestr, sizeof(timestr), timefmtstr, localtime(&epochdiff));

	printf("%s(%d)%s %s %s%s%s%s\n", BOLD, index, NORMAL, message, DIM, ITALIC, timestr, NORMAL);
}

void readItems()
{
	for (int i = 0; i < itemnum; i++) {
		readItem(i);
	}
}

int main(int argc, char *argv[])
{
	current_epoch = time(NULL);
	tlfile = fopen(filename, "a+");
	initDbFile();

	char subject[subjectlen];
	char message[messagelen];
	memset(subject, 0, subjectlen);
	memset(message, 0, messagelen);
	// either:
	// () add a new item with no subject
	// (-s sss xxx) add a new item with subject
	// (-s sss) read items of a specific subject
	// (-a) read all items even finished
	// (-as sss) read all items even finished of a specific subject
	// (-f [sss.]id) mark specific todo as complete
	// -e id === rewrite id
	// -f id === mark id as complete
	// -f sss.id === mark the item that is id WHEN filtering by subject
	for (int i = 1; i < argc; i++) {
		char *a = argv[i];
		if (a[0] == '-' && MORE_FLAGS) {
			switch (a[1]) {
			case 'a':
				INCLUDE_ALL_FLAG = true;
				break;
			case 's':
				SUBJECT_FLAG = true;
				break;
			case 'f':
				COMPLETE_FLAG = true;
				break;
			case 'v':
				VERBOSE_FLAG = true;
				break;
			default:
				printf("Unknown option: %c\n", a[1]);
				return 1;
			}
		} else {
			MORE_FLAGS = false;
			if (SUBJECT_FLAG) {
				strncpy(subject, a, subjectlen);
				SUBJECT_FLAG = false;
				continue;
			} else {
				int curmessagelen = strnlen(message, messagelen);
				if (curmessagelen == 0) {
					strncat(message, a, messagelen);
				} else {
					int lenleft = messagelen - curmessagelen;
					if (lenleft - 1 > 0) {
						strcat(message, " ");
						strncat(message, a, lenleft - 1);
					}
				}
			}
		}
	}

	if (VERBOSE_FLAG)
		printf("version %d; sl %d; ml %d; isz %d; il %d\n", version, subjectlen, messagelen, itemsize, itemnum);
	if (strnlen(message, messagelen) > 0) {
		addItem(subject, message);
	} else {
		readItems(itemnum, tlfile);
	}
	// } else {
	// 	ec = 1;
	// }
	return 0;
}
