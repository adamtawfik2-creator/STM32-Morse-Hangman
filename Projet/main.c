#include "sys/clock.h"
#include <libopencm3/cm3/scb.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/usart.h>
#include <libopencmsis/core_cm3.h>
#include <libopencm3/stm32/timer.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include "Morse.h"

//////////////////////////////////////////
/*                                      */
/*       ABDELSADEK Abdallah et         */
/*       TAWFIK Adam                    */
/*                                      */
//////////////////////////////////////////

//////////////////////////////////////////
#define BP_nucleo_Pressed !(GPIOC_IDR & (1 << 13))
#define BP_Extension_Pressed !(GPIOB_IDR & (1 << 8))
//////////////////////////////////////////
#define POINT_TIME 300
#define TIRET_TIME 3*POINT_TIME
#define BETWEEN_CHAR_TIME POINT_TIME
#define BETWEEN_ALPH_TIME TIRET_TIME
#define BETWEEN_WORDS 7*POINT_TIME
#define SystemCoreClock 16000000  // Set this to your system clock frequency in Hz
//////////////////////////////////////////
#define LED_RED_ON()     gpio_set(GPIOA, GPIO8)   // Turn ON Red LED
#define LED_RED_OFF()    gpio_clear(GPIOA, GPIO8) // Turn OFF Red LED
#define LED_GREEN_ON()   gpio_set(GPIOA, GPIO9)   // Turn ON Green LED
#define LED_GREEN_OFF()  gpio_clear(GPIOA, GPIO9) // Turn OFF Green LED
#define LED_BLUE_ON()    gpio_set(GPIOA, GPIO10)  // Turn ON Blue LED
#define LED_BLUE_OFF()   gpio_clear(GPIOA, GPIO10)// Turn OFF Blue LED
#define LED_ON (GPIOA_ODR |= 1 << 5) // Turn ON LED2
#define LED_OFF (GPIOA_ODR &= ~(1 << 5))// Turn OFF LED2
//////////////////////////////////////////
#define BUZZER_ON()      TIM2_CR1 |= TIM_CR1_CEN;  // Turn ON Buzzer (start PWM)
#define BUZZER_OFF()     TIM2_CR1 &= ~TIM_CR1_CEN; // Turn OFF Buzzer (stop PWM)
#define TIME_BASE 90000  
//////////////////////////////////////////
#define NESSAIS 5
volatile uint32_t systick_counter = 0;
#define TIRET_HZ 850
#define POINT_HZ 500
//////////////////////////////////////////////////////////////////////////
/*fonction pour initialiser le Led tricolore*/
void GPIO_Init(void) {
    rcc_periph_clock_enable(RCC_GPIOA);
    gpio_mode_setup(GPIOA, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO8 | GPIO9 | GPIO10);
}

/*fonction pour initialiser le buzzer*/
void buzzer_pwm_init(uint32_t TIM2_freq) {
    rcc_periph_clock_enable(RCC_GPIOB);
    rcc_periph_clock_enable(RCC_TIM2);
    gpio_mode_setup(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO9);
    gpio_set_af(GPIOB, GPIO_AF1, GPIO9); 
    TIM2_CR1 = 0x0080;  
    TIM2_CR2 = 0x0000;
    TIM2_SMCR = 0x0000;
    TIM2_DIER = 0x0000;
    TIM2_CCMR1 = 0x6800; 
    TIM2_CCMR2 = 0x0000;
    TIM2_CCER = 0x0010;  
    TIM2_CNT = 0x0000;
    uint32_t prescaler = get_APB1TIMCLK() / TIME_BASE - 1;
    uint32_t arr = TIME_BASE / TIM2_freq - 1;
    TIM2_PSC = prescaler;
    TIM2_ARR = arr;
    TIM2_CCR2 = (TIME_BASE / TIM2_freq) * 0.9; 
    TIM2_EGR |= 0x1; 
}

/*fontion pour l'interrupteur*/
void SysTick_Handler(void) {
    systick_counter++;  
}
void delay_ms(uint32_t ms) {
    uint32_t start_time = systick_counter;
    while (systick_counter - start_time < ms) {
    }
}
/*fonction pour initialiser le Led 2 dans le STM32*/
void init_LD2(void) {
    RCC_AHB1ENR |= 0x01;
    GPIOA_MODER = (GPIOA_MODER & 0xFFFFF3FF) | 0x00000400;
    GPIOA_OTYPER &= ~(0x1 << 5);
    GPIOA_OSPEEDR |= 0x03 << 10;
    GPIOA_PUPDR &= 0xFFFFF3FF;
}

/*fonction pour initialiser le Button dans le STM32*/
void init_PB(void) { 
    RCC_AHB1ENR |= (1 << 2);
    GPIOC_MODER &= ~(0b11 << 26);
}

/*fonction pour initialiser le Button dans la carte fille*/
void init_Extension_BP(void) { 
    RCC_AHB1ENR |= (1 << 1);          // Enable GPIOB clock
    GPIOB_MODER &= ~(0b11 << (2 * 8)); // Set PB8 as input
    GPIOB_PUPDR |= (0b01 << (2 * 8));  // Enable pull-up resistor for PB8
}


void init_USART(void) {
    GPIOA_MODER = (GPIOA_MODER & 0xFFFFFF0F) | 0x000000A0;
    GPIOA_AFRL = (GPIOA_AFRL & 0xFFFF00FF) | 0x00007700;
    USART2_BRR = get_APB1CLK() / 9600;
    USART2_CR3 = 0;
    USART2_CR2 = 0;
}

void _putc(const char c) {
    while ((USART2_SR & 0x80) == 0)
        ;
    USART2_DR = c;
}

void _puts(const char *c) {
    int len = strlen(c);
    for (int i = 0; i < len; i++) {
        _putc(c[i]);
    }
}

char _getc(void) {
    char c;
    scanf("%c", &c);
    return c;
}
/////////////////////////////////////////////////////////////////////
/*fontion pour initialiser l'interrupteur*/

void init_SysTick(void) {
    SysTick_Config(SystemCoreClock / 1000); 
}

/*fonction qui renvoie le type de click de n'importe quel button*/
char clickChecker(uint32_t temps){
    if (temps<POINT_TIME){
        return POINT;
    }
    else{
        return TIRET;
    }
}

/*fonction qui renvoie un entier qui represente le button*/
/*clické*/

int get_pressed_button(void) {
    if (BP_nucleo_Pressed && BP_Extension_Pressed) {
        return 3; 
    } else if (BP_nucleo_Pressed) {
        return 1; 
    } else if (BP_Extension_Pressed) {
        return 2; 
    } else {
        return 0; 
    }
}

/*fonction qui renvoie le type de caractère du morse en savant le button et le type de click du buuton*/
char Type(uint32_t temps,int bP){
    if (bP==1){
        if(clickChecker(temps)==POINT){
            return POINT;
        }
        else if (clickChecker(temps)==TIRET){
            return TIRET;
        }
    }
    else if (bP==2)
    {
        if(clickChecker(temps)==POINT){
            return ESPACE;
        }
        else if (clickChecker(temps)==TIRET){
            if (temps>4000){
                return EL;
            }
            else{
                return EM;
            }

        }   
    }
    return '\0'; 
}
/*fonction qui renvoie le caractère clické par le button*/
char fromB(void) {
    char c = '\0';
    uint32_t debut = 0;
    uint32_t temps = 0;

    // Get the current button press state
    int pressed = get_pressed_button();

    if (pressed != 0) {  // If ANY button is pressed
        debut = systick_counter;
        // Wait for button release
        while (get_pressed_button() != 0) {
        }
        temps = systick_counter - debut;
        c = Type(temps, pressed);

    }
    return c;
}

/*fonction responsable à la partie de code pour convertir du morse à des caractères */
/*elle utilise des autres fonctions du code comme append_char_to_string,fromB,delay_ms
    assurer_espace_de_slash,init,decryption et compteur_char_inconnus.*/

void from_Morse_to_caractere(void){
    printf("Please enter your Morse Code:\r\n");
    printf("\r\n");
    printf("\r\n");
    printf("\r\n");
    
    printf("\033[30;47mInstructions:\e[00m\r\n");
    printf("\033[1;32m1. If you click quickly without holding the blue button , it is taken as a dot (POINT) in Morse code.\e[00m\r\n");
    printf("\033[1;32m2. If you hold the blue button , it is taken as a dash (TIRET) in Morse code.\e[00m\r\n");
    printf("\033[1;32m3. If you click quickly without holding the white button , it is taken as a space (ESPACE) between alphabets.\e[00m\r\n");
    printf("\033[1;32m4. If you hold the white button for less than 4s , it is taken as a space between two words (EM) in Morse code.\e[00m.\r\n");
    printf("\033[1;32m5. If you hold the white button for more than 4s , it marks the end of the message (EL).\e[00m\r\n");

    char press_type ='\0';
    char prec ='\0';
    char M[NUM_MAX_CHAR] = "";
    while (press_type!=EL) {
        press_type = fromB(); 
        if (press_type!=EL){
            printf("%c", press_type);  
            append_char_to_string(M, press_type);  
        }
    }
    printf("\r\nInitializing Morse Code...\r\n");
    delay_ms(3000);
    printf("\r\n");
    assurer_espace_de_slash(M);
    printf("message bien structuree: %s",M);
    printf("\r\n");
    Morse_code morse_table[NUM_MORSE_ENTRIES];
    init(morse_table);
    printf("message decrypte: %s\r\n",decryption(M,morse_table));
    _puts("\r\n");
    printf("Nombre de caracteres hors alphabets: %d\r\n",compteur_char_inconnus(decryption(M,morse_table)));
    

}





//////////////////////////////////////////////////////////////////////////
/*ces 3 fonctions initalisent le buzzer, initalisent le temps du buzzer pour le POINT et le TIRET, et convertir une liste des codes morse à des son du buzzer*/
void POINT_BUZZER(void){
    buzzer_pwm_init(POINT_HZ);
    BUZZER_ON();
    delay_ms(POINT_TIME);
    BUZZER_OFF(); 
}

void TIRET_BUZZER(void){
    buzzer_pwm_init(TIRET_HZ);
    BUZZER_ON();
    delay_ms(TIRET_TIME);
    BUZZER_OFF(); 
}


void Morse_to_BUZZER(char** ans){
    _puts("\r\n");
    int i=0;
    while (ans[i] != NULL) { 
        if (strlen(ans[i]) == 0) {
            i++;  
            continue;
        }
        for(size_t j =0;j<strlen(ans[i]);j++){
            if(ans[i][j]==TIRET){
                TIRET_BUZZER();
                _putc('-');
            }
            else if(ans[i][j]==POINT){
                POINT_BUZZER();
                _putc('.');
            } 
            else if(ans[i][j]=='/'){
                _putc('/');
                delay_ms(2000);
                break;
            } 
            delay_ms(500);
        }
        delay_ms(2000);
        _putc(' ');
        i++;
    }
}
//////////////////////////////////////////////////////////////////////////
/*ces deux fonctions initialisent le temps du buzzer et du Led tricolore pour un POINT et un TIRET*/
void POINT_Both(char c){
    buzzer_pwm_init(POINT_HZ);

    if (c=='R' || c=='r' ){
        LED_RED_ON();
        BUZZER_ON();
        delay_ms(POINT_TIME);
        BUZZER_OFF(); 
        LED_RED_OFF(); 
    }
    else if (c=='b' || c=='B' ){
        LED_BLUE_ON();
        BUZZER_ON();
        delay_ms(POINT_TIME);
        BUZZER_OFF(); 
        LED_BLUE_OFF(); 
    }
    else if (c=='g' || c=='G' ){
        LED_GREEN_ON();
        BUZZER_ON();
        delay_ms(POINT_TIME);
        BUZZER_OFF(); 
        LED_GREEN_OFF(); 
    }
    else{
        LED_ON;
        BUZZER_ON();
        delay_ms(POINT_TIME);
        BUZZER_OFF(); 
        LED_OFF;
    }

}

void TIRET_Both(char c){
    buzzer_pwm_init(TIRET_HZ);

    if (c=='R' || c=='r' ){
        LED_RED_ON();
        BUZZER_ON();
        delay_ms(TIRET_TIME);
        BUZZER_OFF(); 
        LED_RED_OFF(); 
    }
    else if (c=='b' || c=='B' ){
        LED_BLUE_ON();
        BUZZER_ON();
        delay_ms(TIRET_TIME);
        BUZZER_OFF(); 
        LED_BLUE_OFF(); 
    }
    else if (c=='g' || c=='G' ){
        LED_GREEN_ON();
        BUZZER_ON();
        delay_ms(TIRET_TIME);
        BUZZER_OFF(); 
        LED_GREEN_OFF(); 
    }
    else{
        LED_ON;
        BUZZER_ON();
        delay_ms(TIRET_TIME);
        BUZZER_OFF(); 
        LED_OFF;
    }

}
/////////////////////////////////////////////////////////////////
/*ces 2 fonctions initalisent le LED, initalisent le temps du LED pour le POINT et le TIRET, et convertir une liste des codes morse à des signales du LED*/
void POINT_LED(char c){
    if (c=='R' || c=='r' ){
        LED_RED_ON();
        delay_ms(POINT_TIME);
        LED_RED_OFF(); 
    }
    else if (c=='b' || c=='B' ){
        LED_BLUE_ON();
        delay_ms(POINT_TIME);
        LED_BLUE_OFF(); 
    }
    else if (c=='g' || c=='G' ){
        LED_GREEN_ON();
        delay_ms(POINT_TIME);
        LED_GREEN_OFF(); 
    }
    else{
        LED_ON;
        delay_ms(POINT_TIME);
        LED_OFF;
    }

}
void TIRET_LED(char c){
    if (c=='R' || c=='r' ){
        LED_RED_ON();
        delay_ms(TIRET_TIME);
        LED_RED_OFF(); 
    }
    else if (c=='b' || c=='B' ){
        LED_BLUE_ON();
        delay_ms(TIRET_TIME);
        LED_BLUE_OFF(); 
    }
    else if (c=='g' || c=='G' ){
        LED_GREEN_ON();
        delay_ms(TIRET_TIME);
        LED_GREEN_OFF(); 
    }
    else{
        LED_ON;
        delay_ms(TIRET_TIME);
        LED_OFF;
    }
}
/////////////////////////////////////////////////////////////////////////////
/*cette fonction est responsable à convertir une liste des codes morse à des son du buzzer  et des signales du LED ensemble*/
void Morse_to_both(char** ans){
    _puts("\r\n");
    int i=0;
    char c;
    _puts("\nPlease CHoose a color for the LED (R,B,G):\r\n");
    c = _getc();
    _putc(c);
    _puts("\r\n");
    while (ans[i] != NULL) { 
        if (strlen(ans[i]) == 0) {
            i++;  
            continue;
        }
        for(size_t j =0;j<strlen(ans[i]);j++){
            if(ans[i][j]==TIRET){
                TIRET_Both(c);
                _putc('-');
            }
            else if(ans[i][j]==POINT){
                POINT_Both(c);
                _putc('.');
            } 
            else if(ans[i][j]=='/'){
                _putc('/');
                delay_ms(2000);
                break;
            } 
            delay_ms(500);
        }
        delay_ms(2000);
        _putc(' ');
        i++;
    }
}
/*cette fonction est responsable à convertir une liste des codes morse à des signales du LED*/

void Morse_to_LED(char** ans){
    _puts("\r\n");
    int i=0;
    char c;
    _puts("\nPlease CHoose a color for the LED (R,B,G):\r\n");
    c = _getc();
    _putc(c);
    _puts("\r\n");
    while (ans[i] != NULL) { 
        if (strlen(ans[i]) == 0) {
            i++;  
            continue;
        }
        for(size_t j =0;j<strlen(ans[i]);j++){
            if(ans[i][j]==TIRET){
                TIRET_LED(c);
                _putc('-');
            }
            else if(ans[i][j]==POINT){
                POINT_LED(c);
                _putc('.');
            } 
            else if(ans[i][j]=='/'){
                _putc('/');
                delay_ms(2000);
                break;
            } 
            delay_ms(500);
        }
        delay_ms(2000);
        _putc(' ');
        i++;
    }
}

/*fonction responsable à la partie de code pour convertir des caractères à un code morse*/
/*elle utilise des autres fonctions du code comme init,_puts,_putc,
    _getc,encryption,Morse_to_LED ,Morse_to_BUZZER et Morse_to_both.*/
void from_caractere_to_Morse(void){
    Morse_code morse_table[NUM_MORSE_ENTRIES];
    init(morse_table);
    char lCar[NUM_MAX_CHAR];
    for (int k = 0; k < NUM_MAX_CHAR; k++) {
        lCar[k] = '\0';
    }
    int i = 0;
    char c;
    _puts("\r\nPlease enter the Text to convert:\r\n");

    do {
        c = _getc();
        if (c != '\n' && i < NUM_MAX_CHAR - 1) { 
            lCar[i++] = c;  
            _putc(c);       
        }
    } while (c != '\r' && i < NUM_MAX_CHAR - 1); 

    lCar[i-1] = '\0';
    _puts("\r\n");
    _puts("\r\nDo you want it to get encrypted using LED (L) or Sound (S) or Both (B):\r\n");
    c = _getc();
    _putc(c);
    
    char** ans = encryption(lCar, morse_table);
    _puts("\r\nmessage encrypte: \r\n");
    if (c=='L' || c=='l' ){
        Morse_to_LED(ans);
    }
    else if(c=='S' || c=='s'){
        Morse_to_BUZZER(ans);
    }
    else{
        Morse_to_both(ans);
    }

}
///////////////////////////////////////////////////////////////////////
/*fonction responsable à la partie de code pou jouer HANGMAN*/
/*elle utilise des autres fonctions du code comme init,fromB,append_char_to_string et decryption */

void Jeu_de_Pendu(void){

    printf("\033[30;47mInstructions:\e[00m\r\n");
    printf("\033[1;32mHeyy!! We are playing Hangman Or in french (Jeu de pendu).\e[00m\r\n");
    printf("\033[1;32mIf you click quickly without holding the blue button , it is taken as a dot (POINT) in Morse code.\e[00m\r\n");
    printf("\033[1;32mIf you hold the blue button , it is taken as a dash (TIRET) in Morse code.\e[00m\r\n");
    printf("\033[1;32mAny click on the White Button to end the Morse of the character To guess\e[00m\r\n");
    printf("\033[1;32mThe number of guesses is %d.\e[00m\r\n",NESSAIS);
    printf("\033[1;32mLet Playy!!..\e[00m\r\n");
    char Liste_Word[][20] = {
    "APPLE", "BANANA", "CHERRY", "DOG", "ELEPHANT",
    "FLOWER", "GUITAR", "HOUSE", "ISLAND", "JACKET",
    "KANGAROO", "LEMON", "MOUNTAIN", "NOTEBOOK", "ORANGE",
    "PENCIL", "QUILT", "RAINBOW", "SUNFLOWER", "TIGER",
    "UMBRELLA", "VILLAGE", "WATERMELON", "XYLOPHONE", "YELLOW",
    "ZEBRA"
    };
    bool winner = false;

    Morse_code morse_table[NUM_MORSE_ENTRIES];
    init(morse_table);
    
    int word_count = sizeof(Liste_Word) / sizeof(Liste_Word[0]);
    srand(systick_counter); 
    int random_index = rand() % word_count;
    char Chosen_Word[20];
    strcpy(Chosen_Word, Liste_Word[random_index]); 

    char Secret_Word[20];
    for (size_t i = 0; i < strlen(Chosen_Word); i++) {
        Secret_Word[i] = '_';
    }
    Secret_Word[strlen(Chosen_Word)] = '\0'; 
    int nessais = NESSAIS;

    while (nessais > 0) {
        printf("\r\nYour Secret Word is: %s\r\n", Secret_Word);

        char press_type = '\0';
        char M[NUM_MAX_CHAR] = "";
        while (press_type != EL && press_type != EM && press_type != ESPACE) {
            press_type = fromB();
            if (press_type != EL && press_type != EM && press_type != ESPACE) {
                printf("%c", press_type);
                append_char_to_string(M, press_type);
            }
        }

        char* dec = decryption(M, morse_table);
        bool trouver = false;

        for (size_t i = 0; i < strlen(Chosen_Word); i++) {
            if (dec[0] == Chosen_Word[i]) {
                Secret_Word[i] = dec[0];
                trouver = true;
            }
        }

        free(dec); // Free allocated memory from decryption

        if (comparer_deux_listc(Secret_Word, Chosen_Word, strlen(Chosen_Word), strlen(Chosen_Word))) {
            printf("\r\nWINNER! The WORD WAS: %s\r\n", Chosen_Word);
            winner = true;
            buzzer_pwm_init(TIRET_HZ);
            LED_RED_ON();
            BUZZER_ON();
            delay_ms(1000);
            BUZZER_OFF();
            delay_ms(1000);
            LED_GREEN_ON();
            BUZZER_ON();
            delay_ms(1000);
            BUZZER_OFF();
            delay_ms(1000);
            LED_RED_OFF();
            BUZZER_ON();
            delay_ms(1000);
            BUZZER_OFF();
            delay_ms(1000);
            LED_BLUE_ON();
            BUZZER_ON();
            delay_ms(1000);
            BUZZER_OFF();
            delay_ms(1000);
            BUZZER_ON();
            LED_GREEN_OFF();
            delay_ms(1000);
            BUZZER_OFF();
            delay_ms(1000);
            LED_BLUE_OFF();
            break;
        }

        if (trouver) {
            printf("\r\nCharacter found!\r\n");
        } else {
            nessais--;
            printf("\r\nIncorrect! Attempts left: %d\r\n", nessais);
        }
    }
    if(!(winner)){
        printf("\r\nGAME OVER! The WORD WAS: %s\r\n", Chosen_Word);
        
    }
}
//////////////////////////////////////////////////////////////////////////
int main(void) {
    
    printf("\e[2J\e[1;1H\r\n");
    printf("\t\t\e[01;32mWelcome to the Morse Code Game!!\e[00m\r\n");
    printf("\e[31mWhich mode do you want to try?!\e[00m\r\n\e[01;37mMorse->Caracters \e[01;33m(CLICK on BLUE BUTTON)\e[00m\r\n\e[01;37mCaracters->Morse \e[01;33m(CLICK on WHITE BUTTON)\e[00m\r\n");
    printf("\e[01;37mHangman \e[01;33m(HOLD THE WHITE or BLUE BUTTON)\e[00m\r\n");

    init_LD2();
    init_PB();
    init_Extension_BP();
    init_USART();
    init_SysTick();
    GPIO_Init();
    
    
    char C='\0';
    while (1){
        C=fromB();
        if (C==POINT){
            from_Morse_to_caractere();
        }
        else if (C=='\0'){}
        else if (C==ESPACE){from_caractere_to_Morse();}
        else if (C==EM || C==EL || C==TIRET){Jeu_de_Pendu();}
    
    }
    
    

    return 0;
}