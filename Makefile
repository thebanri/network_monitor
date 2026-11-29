			
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra

RUN = ./hedef

hedef: step2_crc32.c
	@$(CC) $(CFLAGS) step3_udp.c -o hedef
	@$(RUN)
	@rm -f hedef 

clean:
	rm -f hedef 
