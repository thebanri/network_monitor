CFLAGS = -std=c11 -Wall -Wextra
KAYNAK = $(filter %.c,$(MAKECMDGOALS))
ISIM = $(filter-out %.c all,$(MAKECMDGOALS))

all:
	make sender.c sender utils.c
	make channel.c channel utils.c
	make reciever.c reciever utils.c
	make monitor.c monitor utils.c

$(ISIM): $(KAYNAK)
	gcc $(CFLAGS) $(KAYNAK) -o $@ -lm -lncursesw
