#include <stm32f411xe.h>
#include "tm1637.h"
#define BUTTON 0   // PA0
#define LED    13  // PC13

#define CLK_PIN 6
#define DIO_PIN 7
unsigned char update_display = 0;

int main(void) {
    // Habilita o clock do GPIOA e GPIOC
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;

    // Configura PA0 como entrada
    GPIOA->MODER &= ~(0x3 << (2 * BUTTON)); // limpa os 2 bits do PA0
    GPIOA->PUPDR &= ~(0x3 << (2 * BUTTON));
    GPIOA->PUPDR |=  (0x1 << (2 * BUTTON));


    GPIOC->MODER &= ~(0x3 << (2 * LED));   // limpa os 2 bits do PC13    
    GPIOC->MODER |=  (0x1 << (2 * LED));   // seta "01" = saída

    GPIOC->BSRR = (1 << (LED + 16));

    tm1637_init(GPIOB, CLK_PIN, DIO_PIN); // Exemplo: PB6 = CLK, PB7 = DIO

    // Ajusta brilho médio
    tm1637_set_brightness(4);

    // Limpa display
    tm1637_clear();
    
    // Mostra cada dígito individualmente
    for (uint8_t i = 0; i < 4; i++) {
        tm1637_show_digit(i, i+1, (i==1)); // ponto no segundo dígito
    }

    // Delay para visualização
    for (volatile int i=0; i<1000000; i++);

    // Mostra número decimal
    tm1637_show_number_dec_ex(123, 0b0100, 0); // 1.23, ponto no dígito 2

    for (volatile int i=0; i<1000000; i++);

    // Mostra texto fixo
    tm1637_show_text("AbCd"); // letras permitidas

    for (volatile int i=0; i<1000000; i++);

    // Scroll texto da esquerda para direita
    tm1637_scroll_text_left("HELLO1234", 50, 2);

    // Scroll texto da direita para esquerda
    tm1637_scroll_text_right("HELLO1234", 50, 2);

    // Loop infinito
    while (1) {
        // Exemplo: atualizar número em loop
        for (int n = 0; n <= 9999; n++) {
            tm1637_show_number_dec_ex(n, 0, 1); // com zero à esquerda
            for (volatile int i=0; i<200000; i++); // delay
        }
    }
}
