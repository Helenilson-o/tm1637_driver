#include "tm1637.h"

static tm1637_t tm1637;

static void delay_us(unsigned long us);
static unsigned char get_segments_char(char c);
static unsigned char get_segments_digit(unsigned char digit);

// Inicializa TM1637: pinos e configuração GPIO
void tm1637_init(GPIO_TypeDef *gpio, unsigned char clk_pin, unsigned char dio_pin) {
    tm1637.gpio = gpio;
    tm1637.clk_pin = clk_pin;
    tm1637.dio_pin = dio_pin;

    gpio->MODER &= ~((0x3 << (2 * tm1637.clk_pin)) | (0x3 << (2 * tm1637.dio_pin)));
    gpio->MODER |= ((0x1 << (2 * tm1637.clk_pin)) | (0x1 << (2 * tm1637.dio_pin)));

  
    gpio->OTYPER |= (1 << tm1637.clk_pin) | (1 << tm1637.dio_pin);

    
    gpio->PUPDR &= ~((0x3 << (2 * clk_pin)) | (0x3 << (2 * dio_pin)));
    gpio->PUPDR |= ((0x1 << (2 * clk_pin)) | (0x1 << (2 * dio_pin)));

    
    gpio->BSRR = (1 << tm1637.clk_pin) | (1 << tm1637.dio_pin);
}


void tm1637_start() {
    tm1637.gpio->BSRR = (1 << tm1637.clk_pin) | (1 << tm1637.dio_pin);
    delay_us(1);
    tm1637.gpio->BSRR = (1 << (tm1637.dio_pin + 16)); 
}

void tm1637_stop() {
    tm1637.gpio->BSRR = (1 << (tm1637.clk_pin + 16) | 1 << (tm1637.dio_pin + 16));
    delay_us(1);
    tm1637.gpio->BSRR = (1 << tm1637.clk_pin); 
    delay_us(1);
    tm1637.gpio->BSRR = (1 << tm1637.dio_pin); 

}
unsigned char tm1637_write_byte(unsigned char data) {
    for (unsigned char i = 0; i < 8; i++) {
        tm1637.gpio->BSRR = (1 << (tm1637.clk_pin + 16)); 
        delay_us(1);

        if (data & 0x01)
            tm1637.gpio->BSRR = (1 << tm1637.dio_pin);    
        else
            tm1637.gpio->BSRR = (1 << (tm1637.dio_pin + 16)); 

        delay_us(1);
        tm1637.gpio->BSRR = (1 << tm1637.clk_pin);
        delay_us(1);

        data >>= 1;
    }

    // ACK
    tm1637.gpio->BSRR = (1 << (tm1637.clk_pin + 16)); 
    tm1637.gpio->MODER &= ~(0x3 << (2 * tm1637.dio_pin)); 
    delay_us(1);
    tm1637.gpio->BSRR = (1 << tm1637.clk_pin); 
    delay_us(1);

    unsigned char ack = !(tm1637.gpio->IDR & (1 << tm1637.dio_pin));

    tm1637.gpio->MODER |= (0x1 << (2 * tm1637.dio_pin)); 
    tm1637.gpio->BSRR = (1 << tm1637.dio_pin);           
    tm1637.gpio->BSRR = (1 << (tm1637.clk_pin + 16));  

    return ack;
}

//
// ---- Alto nível ----
//
void tm1637_set_brightness(unsigned char brightness) {
    if (brightness > 7) brightness = 7;
    tm1637_start();
    tm1637_write_byte(0x88 | brightness);
    tm1637_stop();
}

void tm1637_clear(void) {
    tm1637_start();
    tm1637_write_byte(0x40);
    tm1637_stop();

    tm1637_start();
    tm1637_write_byte(0xC0);
    for (int i = 0; i < 4; i++) {
        tm1637_write_byte(0);
    }
    tm1637_stop();
}

void tm1637_show_digit(unsigned char position, unsigned char digit, unsigned char dot) {
    unsigned char seg = get_segments_digit(digit);
    if (dot) seg |= 0x80;

    tm1637_start();
    tm1637_write_byte(0x44);
    tm1637_stop();

    tm1637_start();
    tm1637_write_byte(0xC0 | (position & 0x03));
    tm1637_write_byte(seg);
    tm1637_stop();
}

void tm1637_show_number_dec_ex(int num, unsigned char dots, unsigned char leading_zero) {
    unsigned char segs[4];
    for (int i = 0; i < 4; i++) {
        int d = num % 10;
        num /= 10;
        if (num == 0 && !leading_zero && i < 3)
            segs[i] = 0;
        else
            segs[i] = get_segments_digit(d);
        if (dots & (1 << i))
            segs[i] |= 0x80;
    }

    tm1637_start();
    tm1637_write_byte(0x40);
    tm1637_stop();

    tm1637_start();
    tm1637_write_byte(0xC0);
    for (int i = 3; i >= 0; i--)
        tm1637_write_byte(segs[i]);
    tm1637_stop();
}

void tm1637_show_text(const char *str) {
    unsigned char buf[4] = {0,0,0,0};
    for (int i = 0; i < 4 && str[i]; i++)
        buf[i] = get_segments_char(str[i]);

    tm1637_start();
    tm1637_write_byte(0x40);
    tm1637_stop();

    tm1637_start();
    tm1637_write_byte(0xC0);
    for (int i = 0; i < 4; i++)
        tm1637_write_byte(buf[i]);
    tm1637_stop();
}

// --- helpers locais ---
static void delay_ms(unsigned long ms) { while (ms--) delay_us(1000); }

// escreve exatamente 4 bytes no display (modo auto)
static void tm1637_write4(const unsigned char segs[4]) {
    tm1637_start();
    tm1637_write_byte(0x40); // auto-incremento
    tm1637_stop();

    tm1637_start();
    tm1637_write_byte(0xC0); // endereço inicial
    for (int i = 0; i < 4; i++) tm1637_write_byte(segs[i]);
    tm1637_stop();
}

// converte string em vetor de segmentos, tratando '.'
// retorna o tamanho (n) do vetor de saída
static int encode_string_to_segments(const char *str, unsigned char *out, int out_max) {
    int n = 0;
    for (int i = 0; str[i] != '\0'; i++) {
        char c = str[i];
        if (c == '.') {
            if (n > 0) out[n-1] |= 0x80; // adiciona dot no anterior
            continue;
        }
        if (n < out_max) out[n++] = get_segments_char(c);
    }
    return n;
}

// Scroll para a esquerda (texto entra pela direita)
void tm1637_scroll_text_left(const char *str, unsigned short step_ms, unsigned char repeat) {
    // converte string para segmentos (máx razoável)
    unsigned char segs[96];                        // suporta ~96 chars úteis
    int n = encode_string_to_segments(str, segs, (int)(sizeof(segs)));

    if (n <= 4) {
        // cabe inteiro: só mostra e sai
        unsigned char frame[4] = {0,0,0,0};
        for (int i = 0; i < n; i++) frame[i] = segs[i];
        tm1637_write4(frame);
        return;
    }

    // frames de i = -3 ... n-1 (padding à esquerda com 3 blanks)
    for (unsigned char r = 0; r < (repeat ? repeat : 1); r++) {
        for (int i = -3; i < n; i++) {
            unsigned char frame[4] = {0,0,0,0};
            for (int j = 0; j < 4; j++) {
                int k = i + j;                 // índice no buffer de texto
                if (k >= 0 && k < n) frame[j] = segs[k];
            }
            tm1637_write4(frame);
            delay_ms(step_ms);
        }
    }
}

// Scroll para a direita (texto entra pela esquerda)
void tm1637_scroll_text_right(const char *str, unsigned short step_ms, unsigned char repeat) {
    unsigned char segs[96];
    int n = encode_string_to_segments(str, segs, (int)(sizeof(segs)));

    if (n <= 4) {
        // cabe inteiro: alinha à direita
        unsigned char frame[4] = {0,0,0,0};
        int start = 4 - n;
        for (int i = 0; i < n; i++) frame[start + i] = segs[i];
        tm1637_write4(frame);
        return;
    }

    // frames de i = n+3 ... 0 (padding à direita com 3 blanks)
    for (unsigned char r = 0; r < (repeat ? repeat : 1); r++) {
        for (int i = n + 3; i >= 0; i--) {
            unsigned char frame[4] = {0,0,0,0};
            for (int j = 0; j < 4; j++) {
                int k = i - (3 - j);           // mapeia janela invertida
                if (k >= 0 && k < n) frame[j] = segs[k];
            }
            tm1637_write4(frame);
            delay_ms(step_ms);
        }
    }
}


//
// ---- Tabelas ----
//

static unsigned char get_segments_digit(unsigned char digit) {
    static const unsigned char table[] = {
        0b00111111, // 0
        0b00000110, // 1
        0b01011011, // 2
        0b01001111, // 3
        0b01100110, // 4
        0b01101101, // 5
        0b01111101, // 6
        0b00000111, // 7
        0b01111111, // 8
        0b01101111  // 9
    };
    return (digit < 10) ? table[digit] : 0;
}

static unsigned char get_segments_char(char c) {
    switch (c) {
        case 'A': return 0b01110111;
        case 'b': return 0b01111100;
        case 'C': return 0b00111001;
        case 'd': return 0b01011110;
        case 'E': return 0b01111001;
        case 'F': return 0b01110001;
        case 'H': return 0b01110110;
        case 'L': return 0b00111000;
        case 'P': return 0b01110011;
        case 'U': return 0b00111110;
        case 'o': return 0b01011100;
        case 'O': return 0b00111111;
        case '0' ... '9': return get_segments_digit(c - '0');
        default: return 0;
    }
}

//
// ---- Delay ----
//
static void delay_us(unsigned long us) {
    volatile unsigned long count = (SystemCoreClock / 1000000UL) * us;
    while (count--) {
        __NOP();
    }
}