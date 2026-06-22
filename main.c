/*****************************************************************************/
/*                                                                           */
/* Author: Arjun Ravi
 * ECET 339 - Lab 9
 *
 * FILENAME                                                                  */
/*   main.c                                                                  */
/*                                                                           */
/* DESCRIPTION                                                               */
/*  Getting started with CCS and the TMS320C5515 USB Stick                   */
/*                                                                           */
/*****************************************************************************/

#include "stdio.h"
#include "usbstk5515.h"
#include "aic3204.h"
#include "PLL.h"
#include "stereo.h"
#include "sinewaves.h"

//#define AM
//#define SingleEcho
//#define Reverb
//#define Vibrato
#define FeedbackEcho

#define SAMPLES_PER_SECOND 8000
#define GAIN_IN_dB 36
#define DELAY 4000
#define DELAY_LINE_LEN 8000
#define mod(x,m) (((x < 0) ? ((x % m) + m) : x) % m)

Int16 x_left;
Int16 x_right;
Int16 y_left;
Int16 y_right;
Int16 x, y, x_delayed, x1_delayed, x2_delayed, x3_delayed, x4_delayed, x5_delayed, x6_delayed, y_delayed;

unsigned long int i = 0;
Int16 delay_line[DELAY_LINE_LEN] = {0};
int delay_line_index = 0;
long temp;

void main(void) 
{
    USBSTK5515_init( );
    pll_frequency_setup(100);
    aic3204_hardware_init();
    aic3204_init();
    set_sampling_frequency_and_gain(SAMPLES_PER_SECOND, GAIN_IN_dB);

    for ( i = 0; i < SAMPLES_PER_SECOND * 600L; i++ )
    {
        aic3204_codec_read(&x_left, &x_right);
        x = stereo_to_mono(x_left, x_right);

        #ifdef AM
            signed short int frequency = 500;
            signed short int amplitude = 28912;
            signed int sinewave1 = generate_sinewave_1(frequency, amplitude, SAMPLES_PER_SECOND);
            temp = ((long)x*sinewave1>>15);
            y_left = (int)temp;
            y_right = y_left;
        #endif

        #ifdef SingleEcho
            delay_line[delay_line_index] = x; // push x[n] into delay line
            x_delayed = delay_line[ mod(delay_line_index - DELAY, DELAY_LINE_LEN) ];
            temp = ((long)x_delayed*16384>>15);
            y_left = x + (int)temp;
            y_right = y_left;
            delay_line_index++; // take care of delay line index
            if(delay_line_index >= DELAY_LINE_LEN) delay_line_index = 0;
        #endif

        #ifdef Reverb
            int d1 = 400;   // 50 ms
            int d2 = 800;   // 100 ms
            int d3 = 1200;  // 150 ms
            int d4 = 1600;  // 200 ms
            int d5 = 2000;  // 250 ms
            int d6 = 2400;  // 300 ms

            Int16 g1 = 0.400 * 32768; // 13107
            Int16 g2 = 0.071 * 32768; // 2324
            Int16 g3 = 0.211 * 32768; // 6902
            Int16 g4 = 0.458 * 32768; // 14979
            Int16 g5 = 0.396 * 32768; // 12973
            Int16 g6 = 0.479 * 32768; // 15676

            delay_line[delay_line_index] = x; // push x[n] into delay line
            x1_delayed = delay_line[ mod(delay_line_index - d1, DELAY_LINE_LEN) ];
            x2_delayed = delay_line[ mod(delay_line_index - d2, DELAY_LINE_LEN) ];
            x3_delayed = delay_line[ mod(delay_line_index - d3, DELAY_LINE_LEN) ];
            x4_delayed = delay_line[ mod(delay_line_index - d4, DELAY_LINE_LEN) ];
            x5_delayed = delay_line[ mod(delay_line_index - d5, DELAY_LINE_LEN) ];
            x6_delayed = delay_line[ mod(delay_line_index - d6, DELAY_LINE_LEN) ];
            temp = ((long)x1_delayed*g1>>15) + ((long)x2_delayed*g2>>15) +
            ((long)x3_delayed*g3>>15) + ((long)x4_delayed*g4>>15) +
            ((long)x5_delayed*g5>>15) + ((long)x6_delayed*g6>>15);
            y_left = x + (int)temp;
            y_right = y_left;
            delay_line_index++; // take care of delay line index
            if(delay_line_index >= DELAY_LINE_LEN) delay_line_index = 0;
        #endif

        #ifdef Vibrato
            delay_line[delay_line_index] = x; // push x[n] into delay line
            signed int delay = generate_sinewave_1(5, 20, SAMPLES_PER_SECOND) + 60; // 5ms= 40 sample, 10ms= 80 samples A= (40+ 80)/2= 50, B= (80-40)/2= 20
            x_delayed = delay_line[ mod(delay_line_index - delay, DELAY_LINE_LEN)];
            y_left = x_delayed;
            y_right = y_left;
            delay_line_index++; // take care of delay line index
            if(delay_line_index >= DELAY_LINE_LEN) delay_line_index = 0;
        #endif

        #ifdef FeedbackEcho
            y_delayed = delay_line[ mod(delay_line_index - 4000, DELAY_LINE_LEN) ];
            temp = ((long)x*24576>>15) + ((long)y_delayed*3277>>15);
            y = (int)temp;
            delay_line[delay_line_index] = y; // push y[n] into delay line
            y_left = y;
            y_right = y_left;
            delay_line_index++; // take care of delay line index
            if(delay_line_index >= DELAY_LINE_LEN) delay_line_index = 0;
        #endif
        aic3204_codec_write(y_left, y_right);
    }

    aic3204_disable();
    SW_BREAKPOINT;
}


