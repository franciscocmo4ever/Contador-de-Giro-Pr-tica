#! /bin/bash

clear
echo ==============================================================
avr-gcc -Wall -mmcu=atmega328p -g  -c  11_Contador_de_Giro_Pratica.c

avr-gcc -g -mmcu=atmega328p -o 11_Contador_de_Giro_Pratica.elf 11_Contador_de_Giro_Pratica.o  

avr-objcopy -j .text -j .data -O ihex 11_Contador_de_Giro_Pratica.elf 11_Contador_de_Giro_Pratica.hex
echo ==============================================================
