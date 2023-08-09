default:
	gcc -fdiagnostics-color=always -Wall -g tl.c -o tl -lbsd
all:
	gcc -fdiagnostics-color=always -Wall -g tl.c -o tl -lbsd
	gcc -fdiagnostics-color=always -Wall -g bitmap.c -o bitmap
	gcc -fdiagnostics-color=always -Wall -g entropy.c -o entropy -lm
test:
	rm .tl; for i in 1 2 3 4 5 6 7 8 9 10; do ./tl -s abc$$i too long for the buffer; done; ./tl; ./bitmap .tl 30 3; hexdump -C -s 3 .tl; ./entropy .tl
clean:
	rm .tl; rm tl; rm bitmap; rm entropy
