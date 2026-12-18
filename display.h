#ifndef _DISPLAY_H_
#define _DISPLAY_H_

#if 0

void I2C1_EV_ISR(void);
void displayInit(void);
void displayTask500ms(void);
void displayTaskBgnd(void);

#else

#define I2C1_EV_ISR ISR_Invalid

static void displayInit(void) {
}

static void displayTask500ms(void) {
}

static void displayTaskBgnd(void) {
}

#endif

#endif
