tm: *.c *.h
	clang -Wall -Wextra -pthread David-code/*.c -o tm

clean:
	rm -f tm
