#ifndef MORSE_H
#define MORSE_H

#include <stdbool.h>
#include <string.h>

#define POINT '.'
#define TIRET '-'
#define ESPACE ' '
#define EL '#'
#define EM '/'
#define ERREUR '!'
#define LMAX 10
#define NUM_MORSE_ENTRIES 37
#define NUM_MAX_CHAR 150

typedef struct {
    char C;              // Represents the character being encoded (e.g., 'A').
    char CtoM[LMAX];     // Holds the Morse code representation as a string.
} Morse_code;
typedef Morse_code Morse_list[NUM_MORSE_ENTRIES];
void init(Morse_code morse_table[NUM_MORSE_ENTRIES]);
bool comparer_deux_listc(char array1[], char array2[], int length1, int length2);
void append_char_to_string(char *str, char c);
char majuscule(char c);
char fromMtoC(char liste[LMAX],Morse_code listeM[NUM_MORSE_ENTRIES]);
char* fromCtoM(char charactere,Morse_code listeM[NUM_MORSE_ENTRIES]);
char** encryption(char characteres[NUM_MAX_CHAR],Morse_code listeM[NUM_MORSE_ENTRIES]);
void assurer_espace_de_slash(char* str);
int compteur_char_inconnus(char *str);
void parser(char* Mstring, char characteres[NUM_MAX_CHAR][LMAX]);
char* decryption(char* Mstring,Morse_code listeM[NUM_MORSE_ENTRIES]);

#endif
