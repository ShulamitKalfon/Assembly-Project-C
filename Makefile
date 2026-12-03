assembler: assembler.o preassembler.o preassemblerfunc.o globals.o firstpass.o firstpassfunc.o secondpass.o secondpassfunc.o data_image.o code_image.o utils.o symbol.o
	gcc -Wall -ansi -pedantic -g assembler.o preassembler.o preassemblerfunc.o globals.o firstpass.o firstpassfunc.o secondpass.o secondpassfunc.o data_image.o code_image.o utils.o symbol.o -o assembler -lm

assembler.o: assembler.c globals.h preassembler.h preassemblerfunc.h firstpass.h firstpassfunc.h secondpass.h secondpassfunc.h data_image.h code_image.h symbol.h utils.h
	gcc -Wall -ansi -pedantic -g -c assembler.c -o assembler.o
	
preassembler.o:preassembler.c preassembler.h preassemblerfunc.h globals.h
	gcc -Wall -ansi -pedantic -g -c preassembler.c -o preassembler.o

preassemblerfunc.o:preassemblerfunc.c preassemblerfunc.h globals.h
	gcc -Wall -ansi -pedantic -g -c preassemblerfunc.c -o preassemblerfunc.o 

globals.o:globals.c globals.h
	gcc -Wall -ansi -pedantic -g -c globals.c -o globals.o 
	
firstpass.o: firstpass.c firstpass.h firstpassfunc.h globals.h utils.h data_image.h code_image.h
	gcc -Wall -ansi -pedantic -g -c firstpass.c -o firstpass.o
	
firstpassfunc.o: firstpassfunc.c firstpassfunc.h globals.h utils.h data_image.h code_image.h
	gcc -Wall -ansi -pedantic -g -c firstpassfunc.c -o firstpassfunc.o

secondpass.o: secondpass.c secondpass.h secondpassfunc.h globals.h utils.h data_image.h code_image.h symbol.h
	gcc -Wall -ansi -pedantic -g -c secondpass.c -o secondpass.o

secondpassfunc.o: secondpassfunc.c secondpassfunc.h globals.h utils.h data_image.h code_image.h symbol.h
	gcc -Wall -ansi -pedantic -g -c secondpassfunc.c -o secondpassfunc.o
	
data_image.o: data_image.c data_image.h globals.h
	gcc -Wall -ansi -pedantic -g -c data_image.c -o data_image.o
	
code_image.o: code_image.c code_image.h globals.h
	gcc -Wall -ansi -pedantic -g -c code_image.c -o code_image.o
	
utils.o: utils.c utils.h globals.h 
	gcc -Wall -ansi -pedantic -g -c utils.c -o utils.o
	
symbol.o: symbol.c symbol.h globals.h
	gcc -Wall -ansi -pedantic -g -c symbol.c -o symbol.o
	

