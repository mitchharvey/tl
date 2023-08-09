default:
	gcc -fdiagnostics-color=always -Wall -g main.c -o main -lbsd
all:
	gcc -fdiagnostics-color=always -Wall -g main.c -o main -lbsd
	gcc -fdiagnostics-color=always -Wall -g bitmap.c -o bitmap
	gcc -fdiagnostics-color=always -Wall -g entropy.c -o entropy -lm
test:
	rm .tl; for i in 1 2 3 4 5 6 7 8 9 10; do ./main abc$$i def; done; ./main; ./bitmap .tl 30 3; hexdump -C .tl; ./entropy .tl
clean:
	rm .tl; rm main; rm bitmap; rm entropy
