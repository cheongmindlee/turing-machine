tm: David-code/*.c David-code/*.h
	gcc -Wall -Wextra -pthread David-code/*.c -o tm

clean:
	rm -f tm
