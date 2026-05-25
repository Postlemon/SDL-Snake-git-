all:
	g++ -I src/include -L src/lib/x86 -o main main.cpp -lmingw32 -lSDL3 -lSDL3_ttf

run: all
	./main

clean:
	rm -f main.exe main