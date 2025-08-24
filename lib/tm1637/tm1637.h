#ifndef TM1637_H
#define TM1637_H

#include<stm32f411xe.h>  // ou o header do seu STM32

// Estrutura do display (interna ao .c, mas declarada aqui para init)
typedef struct {
    GPIO_TypeDef *gpio;
    unsigned char clk_pin;
    unsigned char dio_pin;
} tm1637_t;

// Inicialização do display
void tm1637_init(GPIO_TypeDef *gpio, unsigned char clk_pin, unsigned char dio_pin);

// Ajusta brilho (0 a 7)
void tm1637_set_brightness(unsigned char brightness);

// Limpa o display
void tm1637_clear(void);

// Mostra um dígito (0–9) na posição 0–3, opcionalmente com ponto
void tm1637_show_digit(unsigned char position, unsigned char digit, unsigned char dot);

// Mostra um número decimal em até 4 dígitos
// dots: bits 0–3 definem pontos decimais
// leading_zero: 1 mantém zeros à esquerda
void tm1637_show_number_dec_ex(int num, unsigned char dots, unsigned char leading_zero);

// Mostra texto em até 4 caracteres
// Letras disponíveis: A, b, C, d, E, F, H, L, P, U, o
// Dígitos 0–9 também são aceitos, '.' adiciona ponto ao anterior
void tm1637_show_text(const char *str);

// Scroll de texto (máx ~96 caracteres)
// step_ms: delay entre frames em ms
// repeat: quantas vezes repetir (0 ou 1 = uma vez)
void tm1637_scroll_text_left(const char *str, unsigned short step_ms, unsigned char repeat);
void tm1637_scroll_text_right(const char *str, unsigned short step_ms, unsigned char repeat);

#endif // TM1637_H
