#include <msp430.h>

#define ESC_MIN     1000
#define ESC_MID     1500
#define ESC_MAX     2000
#define ESC_PERIOD  20000

#define ADC_MAX     1023
#define ADC_MID     512
#define ADC_DEADZONE 20

unsigned int adc[2];

unsigned int mapADCtoESC(unsigned int adcVal)
{
    long mapped;

    if (adcVal < 0)       adcVal = 0;
    if (adcVal > ADC_MAX) adcVal = ADC_MAX;

    int centered = (int)adcVal - ADC_MID;
    if (centered > -ADC_DEADZONE && centered < ADC_DEADZONE)
        return ESC_MID;
    mapped = ESC_MID + ((long)centered * (ESC_MAX - ESC_MID)) / ADC_MID;


    if (mapped < ESC_MIN) mapped = ESC_MIN;
    if (mapped > ESC_MAX) mapped = ESC_MAX;

    return (unsigned int)mapped;
}

int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;
    BCSCTL1 = CALBC1_1MHZ;
    DCOCTL  = CALDCO_1MHZ;

    // Sample both joystick axes on A0 and A1, repeat continuously
    ADC10CTL1 = INCH_1 + CONSEQ_3;
    ADC10CTL0 = ADC10SHT_2 + MSC + ADC10ON;
    ADC10AE0  = BIT0 + BIT1;
    ADC10DTC1 = 2;

    P2DIR |= 0xFF;
    P2SEL |= 0xFF;
    P1DIR  = BIT6;
    P1OUT |= BIT6;

    // 50Hz PWM, motors start at minimum so the ESCs can arm
    TA1CTL   = TASSEL_2 | MC_1;
    TA1CCR0  = ESC_PERIOD - 1;
    TA1CCTL1 = OUTMOD_7;
    TA1CCTL2 = OUTMOD_7;
    TA1CCR1  = ESC_MIN;
    TA1CCR2  = ESC_MIN;

    // Give the ESCs a few seconds to recognize the low signal and arm
    __delay_cycles(3000000);
    P1OUT &= ~BIT6;

    while (1)
    {
        ADC10CTL0 &= ~ENC;
        while (ADC10CTL1 & BUSY);
        ADC10SA    = (unsigned int)adc;
        ADC10CTL0 |= ENC + ADC10SC;
        while (ADC10CTL1 & BUSY);

        // adc[0] is Y axis, adc[1] is X axis (DTC fills in reverse channel order)
        TA1CCR1 = mapADCtoESC(adc[0]);
        TA1CCR2 = mapADCtoESC(adc[1]);
    }

    return 0;
}