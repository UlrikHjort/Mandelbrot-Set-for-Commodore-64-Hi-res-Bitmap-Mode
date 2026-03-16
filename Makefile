FILE_NAME = mandelbrot

.PHONY: all clean

all: $(FILE_NAME)_disk.d64

$(FILE_NAME)_disk.d64: $(FILE_NAME).c
	cl65 -t c64 $(FILE_NAME).c -o $(FILE_NAME).prg
	rm -f $(FILE_NAME)_disk.d64
	c1541 -format diskname,id d64 $(FILE_NAME)_disk.d64 -attach $(FILE_NAME)_disk.d64 -write $(FILE_NAME).prg $(FILE_NAME)

clean:
	rm -f $(FILE_NAME).prg $(FILE_NAME)_disk.d64
