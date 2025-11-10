#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "Morse.h"

void init(Morse_code morse_table[NUM_MORSE_ENTRIES]){
    Morse_code morse_tabletmp[NUM_MORSE_ENTRIES]= {
        {'A', ".-"},
        {'B', "-..."},
        {'C', "-.-."},
        {'D', "-.."},
        {'E', "."},
        {'F', "..-."},
        {'G', "--."},
        {'H', "...."},
        {'I', ".."},
        {'J', ".---"},
        {'K', "-.-"},
        {'L', ".-.."},
        {'M', "--"},
        {'N', "-."},
        {'O', "---"},
        {'P', ".--."},
        {'Q', "--.-"},
        {'R', ".-."},
        {'S', "..."}, 
        {'T', "-"},
        {'U', "..-"},
        {'V', "...-"},
        {'W', ".--"},
        {'X', "-..-"},
        {'Y', "-.--"},
        {'Z', "--.."},
        {'0', "-----"},
        {'1', ".----"},
        {'2', "..---"},
        {'3', "...--"},
        {'4', "....-"},
        {'5', "....."},
        {'6', "-...."},
        {'7', "--..."},
        {'8', "---.."},
        {'9', "----."},
        {' ', "/"}
    };
    for (int i = 0; i < NUM_MORSE_ENTRIES; i++) {
        morse_table[i] = morse_tabletmp[i];
    }

}
    
bool comparer_deux_listc(char array1[], char array2[], int length1, int length2) {
    if (length1 != length2) {
        return false;
    }
    for (int i = 0; i < length1; i++) {
        if (array1[i] != array2[i]) {
            return false;  
        }
    }
    return true;
}
void append_char_to_string(char *str, char c) {
    size_t len = strlen(str);
    
    if (len < NUM_MAX_CHAR - 1) {
        str[len] = c;       
        str[len + 1] = '\0'; 
    } else {
        printf("Error: String is too long to append a character.\n");
    }
}
char majuscule(char c) {
    if (c >= 'a' && c <= 'z') {
        return c - 'a' + 'A';  
    }
    return c;  
}


char fromMtoC(char liste[LMAX],Morse_code listeM[NUM_MORSE_ENTRIES]){
    int lliste=strlen(liste);
    int i;
    int lM;
    for (i=0;i<NUM_MORSE_ENTRIES;i++){
        lM=strlen(listeM[i].CtoM);
        if(comparer_deux_listc(liste,listeM[i].CtoM,lliste,lM)){
            return listeM[i].C;
        }
    }
    return '!';

}
char* fromCtoM(char charactere,Morse_code listeM[NUM_MORSE_ENTRIES]){
    int i;
    for (i=0;i<NUM_MORSE_ENTRIES;i++){
        
        if(majuscule(charactere)==listeM[i].C){
            return listeM[i].CtoM;
        }
    }
    return "!";

}
char** encryption(char characteres[NUM_MAX_CHAR],Morse_code listeM[NUM_MORSE_ENTRIES]){
    int nc=strlen(characteres);
    char **enc = (char**)malloc(nc * sizeof(char*));
    for(int i =0;i<nc;i++){
        enc[i] = (char*)malloc(LMAX * sizeof(char));
        strcpy(enc[i], fromCtoM(characteres[i], listeM));
    }
    return enc;
}

int compteur_char_inconnus(char *str){
    int comp=0;
    int length = strlen(str);
    for(int i = 0;i<length;i++){
        comp+=((str[i]=='!')?1:0);
    }
    return comp;
}

void assurer_espace_de_slash(char* str) {
    int length = strlen(str);
    for (int i = 0; i < length; i++) {
        if (str[i] == '/') {
            if (i > 0 && str[i - 1] != ' ') {
                memmove(&str[i + 1], &str[i], length - i + 1);  
                str[i] = ' ';  
                length++;
            }
            if (i < length - 1 && str[i + 1] != ' ') {
                memmove(&str[i + 2], &str[i + 1], length - i);  
                str[i + 1] = ' ';  
                length++;
            }
        }
    }
}



// Parser function to split Morse code into characters
void parser(char* Mstring, char characteres[NUM_MAX_CHAR][LMAX]) {
    int i = 0, j = 0;
    for (int k = 0; k < NUM_MAX_CHAR; k++) {
        characteres[k][0] = '\0';
    }
    while (Mstring[i] != '\0') {
        switch (Mstring[i]) {
            case POINT:
                if (strlen(characteres[j]) < LMAX - 1) {
                    strcat(characteres[j], ".");
                }
                break;
            case TIRET:
                if (strlen(characteres[j]) < LMAX - 1) {
                    strcat(characteres[j], "-");
                }
                break;
            case ' ':
                j++;
                if (j >= NUM_MAX_CHAR) {
                    printf("Erreurr: pas de character Morse comme cela.\n");
                    return;
                }
                break;
            case '/':
                if (strlen(characteres[j]) < LMAX - 1) {
                    strcat(characteres[j], "/");
                }
                break;
            case ERREUR:
                strcat(characteres[j], "!");
                break;

            default:
                break;
        }
        if (j >= NUM_MAX_CHAR) {
            printf("Error: Too many Morse code characters.\n");
            return;
        }
        i++;
    }
}

// Decryption function: Convert the parsed Morse code to characters
char* decryption(char* Mstring, Morse_code listeM[NUM_MORSE_ENTRIES]) {
    char characteres[NUM_MAX_CHAR][LMAX];
    parser(Mstring, characteres);
    
    int nc = 0;
    for (int i = 0; i < NUM_MAX_CHAR; i++) {
        if (strlen(characteres[i]) > 0) {
            nc++;
        }
    }

    // Allocate memory for decrypted message
    char *dec = (char*)malloc(nc + 1);  // +1 for the null-terminator
    if (dec == NULL) {
        printf("Error: Memory allocation failed.\n");
        return NULL;
    }

    // Convert Morse to characters
    for (int i = 0; i < nc; i++) {
        dec[i] = fromMtoC(characteres[i], listeM);
    }
    dec[nc] = '\0';  // Null-terminate the string

    return dec;
}
