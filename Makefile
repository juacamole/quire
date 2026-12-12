quire: *.c *.h
	cc -Wall -Wextra -O2 *.c -o quire

debug: *.c *.h
	cc -Wall -Wextra -g -fsanitize=address,undefined *.c -o quire

clean:
	rm -f quire

.PHONY: debug clean
