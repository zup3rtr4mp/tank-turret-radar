CC      = arm-none-eabi-gcc
CFLAGS  = -mcpu=cortex-m0plus -mthumb -Os -g -std=gnu11 -Wall -Wextra \
          -ffunction-sections -fdata-sections -Isrc -isystem vendor -DCPU_MKL25Z128VLK4
LDFLAGS = -T kl25z.ld -nostartfiles --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections
SRC     = src/main.c src/radar.c src/startup.c
HOSTCC  = gcc -std=c11 -Wall -Wextra -Werror -Isrc

all: radar.srec

radar.elf: $(SRC) src/radar.h kl25z.ld
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $@
	arm-none-eabi-size $@

radar.srec: radar.elf
	arm-none-eabi-objcopy -O srec $< $@

test:
	$(HOSTCC) tests/test_radar.c src/radar.c -o test_radar && ./test_radar

sim:
	$(HOSTCC) pc/sim.c src/radar.c -o sim

clean:
	rm -f radar.elf radar.srec test_radar sim
