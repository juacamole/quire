quire: *.c *.h style/default.css
	cc -Wall -Wextra -O2 *.c -o quire

debug: *.c *.h style/default.css
	cc -Wall -Wextra -g -fsanitize=address,undefined *.c -o quire

clean:
	rm -f quire

.PHONY: debug clean
