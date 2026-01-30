/*******************************************************************************
  Main Source File

  Company:
    Microchip Technology Inc.

  File Name:
    main.c

  Summary:
    This file contains the "main" function for a project.

  Description:
    This file contains the "main" function for a project.  The
    "main" function calls the "SYS_Initialize" function to initialize the state
    machines of all modules in the system
 *******************************************************************************/

// *****************************************************************************
// *****************************************************************************
// Section: Included Files
// *****************************************************************************
// *****************************************************************************

#include <stddef.h>                     // Defines NULL
#include <stdbool.h>                    // Defines true
#include <stdlib.h>                     // Defines EXIT_FAILURE
#include "definitions.h"                // SYS function prototypes


// *****************************************************************************
// *****************************************************************************
// Section: User Defined Macros
// *****************************************************************************
// *****************************************************************************
#define TEMP_MAX                        (100.0F)   //temperature in C corresponding to 20mA
#define TEMP_MIN                        (0.0F)     //temperature in C corresponding to 4mA
#define DAC_COUNT_20mA                  (4000U)    //dac value for 20mA of current //0xBFF
#define DAC_COUNT_4mA                   (135U)     //dac value for 4mA of current //0x064
#define TEMP_DIFFERENCE                 (TEMP_MAX - TEMP_MIN)
#define DAC_COUNT_DIFFERENCE_4_20_mA    (DAC_COUNT_20mA - DAC_COUNT_4mA) 
#define DAC_MAX_COUNT                   (4095U)
#define DAC_MIN_COUNT                   (0U)
#define LED_ON()                        LED_Clear();
#define LED_OFF()                       LED_Set();
#define VDD                             (5.0F)
#define ADC_MAX_COUNT                   (4095U)
#define ADC_REFERENCE_VOLTAGE           (2.5F)
#define ADC_STEP_SIZE                   (ADC_REFERENCE_VOLTAGE / (ADC_MAX_COUNT+1))
#define OFFSET                          (200)
#define RTC_COMPARATOR_GENERATOR        4
#define ADC_START_CONVERSION_USER       15
#define MCP48CMD21_VREF_REG_ADDRESS     0x08
#define MCP48CMD21_DAC_REG_ADDRESS      0x00
#define RESET                           0
#define MCP48CMD21_DAC_VREF_VALUE       0x03
#define HUNDRED_MILLISECS               100
#define TEN_SECS                        0x2710
#define SET                             1
#define CLEAR                           0
#define TEMPERATURE_SENSOR_CONSTANT1    -66.875F
#define TEMPERATURE_SENSOR_CONSTANT2    218.75F
// *****************************************************************************
// *****************************************************************************
// Section: User Defined Variables
// *****************************************************************************
// *****************************************************************************
uint32_t result = 0;
uint16_t TX4_20mA_dacCount = 0;
volatile bool adcConvCompleteInterrupt = false;
uint16_t SHT_temperatureReading = 0;
bool sleeping = false;


// *****************************************************************************
// *****************************************************************************
// Section: User Defined Functions
// *****************************************************************************
// *****************************************************************************
uint16_t ConvertTemptoDACCount(float temperature);
float SHT_GetTemperature(void);
void SHT_Reset(void);
void ADC_ResultReadyCallback(uint32_t status, uintptr_t context);
void DAC_Write(uint8_t address, uint16_t Data);
void POT_Wiper_Dec(void);
void DIGIPOT_factory(void);


// *****************************************************************************
// *****************************************************************************
// Section: Main Entry Point
// *****************************************************************************
// *****************************************************************************

int main(void) {
    /* Initialize all modules */
    SYS_Initialize(NULL);

    //Reset the Temperature sensor on SHT-AN Click
    SHT_Reset();

    // 2. Configure RTC
    RTC_Timer32CompareSet(TEN_SECS); // Set compare value to 10sec
    RTC_Timer32Start(); // Start RTC

    // 3. Configure Event System
    EVSYS_GeneratorEnable(EVSYS_CHANNEL_0, RTC_COMPARATOR_GENERATOR); // RTC_CMP generator
    EVSYS_UserEnable(EVSYS_CHANNEL_0, ADC_START_CONVERSION_USER); // ADC0 Start Conversion user

    // 4. Configure ADC
    ADC0_ChannelSelect(ADC_POSINPUT_AIN26, ADC_NEGINPUT_GND);
    ADC0_REGS->ADC_EVCTRL = ADC_EVCTRL_STARTEI_Msk;
    ADC0_InterruptsEnable(ADC_INTFLAG_RESRDY_Msk);
    ADC0_CallbackRegister(ADC_ResultReadyCallback, (uintptr_t) NULL);
    ADC0_Enable();

    SYS_Tasks();
    SYSTICK_TimerStart();

    DAC_Write(MCP48CMD21_VREF_REG_ADDRESS, MCP48CMD21_DAC_VREF_VALUE); //MCP48CMD21 DAC VREF value is 03
    SYSTICK_DelayMs(HUNDRED_MILLISECS);

    DAC_Write(MCP48CMD21_DAC_REG_ADDRESS, RESET); //resets the DAC
    SYSTICK_DelayMs(HUNDRED_MILLISECS);

    DIGIPOT_factory(); //To adjust digital potentiometer
    while (true) {
        if (adcConvCompleteInterrupt == SET) {

            //To indicate MCU is in Active mode
            LED_ON();
            printf("\n\rWakeup\n");

            //read temperature from sensor
            SHT_temperatureReading = SHT_GetTemperature();
            printf("Temperature : %d C\r\n", SHT_temperatureReading);

            //convert temp into equivalent DAC count
            TX4_20mA_dacCount = ConvertTemptoDACCount(SHT_temperatureReading);

            //Transmit the data through SPI interface, which perform DAC write on EV34C35A board
            DAC_Write(MCP48CMD21_DAC_REG_ADDRESS, TX4_20mA_dacCount);

            printf("Setting EV34C35A (4-20mA) click DAC value to %u\n\n\r", TX4_20mA_dacCount);

            //Clear the flag
            adcConvCompleteInterrupt = CLEAR;
            sleeping = false;
        } else if (!sleeping) {
            SYSTICK_DelayMs(500);
            printf("\nEntered sleep mode\n");
            LED_OFF();
            sleeping = true;
        } else {
            __WFI();
        }
    }

    /* Execution should not come here during normal operation */
    return ( EXIT_FAILURE);
}

/**
 * @brief This function converts measured temperature into DAC count to set equivalent 
        current between 4mA and 20mA. DAC is present on EV34C35A microchip board.
 * @param temperature - measured temperature in degree C
 * @return equivalent current between 4mA and 20mA
 */
uint16_t ConvertTemptoDACCount(float temperature) {
    float dacCount;

    dacCount = (float) DAC_COUNT_DIFFERENCE_4_20_mA / TEMP_DIFFERENCE;
    dacCount = (float) (dacCount * (temperature - TEMP_MIN));
    dacCount = dacCount + DAC_COUNT_4mA;

    //limit DAC value between 0 and 4095  
    dacCount = ((dacCount > DAC_MAX_COUNT) ? (DAC_MAX_COUNT) : (dacCount));
    dacCount = ((dacCount < DAC_MIN_COUNT) ? (DAC_MIN_COUNT) : (dacCount));

    return (uint16_t) dacCount;
}

/**
 * @brief This function reads the measured temperature sensor (SHT-AN click) data
   and converts it into an equivalent voltage and temperature data.
 * @param void
 * @return temperature value
 */
float SHT_GetTemperature(void) {
    float temperature = 0.0F;
    float equivalentVoltage = 0.0F;
    uint32_t adcReading = 0;

    while (!ADC0_ConversionIsFinished());
    adcReading = ADC0_ConversionResultGet();
    equivalentVoltage = adcReading * ADC_STEP_SIZE;
    temperature = (TEMPERATURE_SENSOR_CONSTANT1 + TEMPERATURE_SENSOR_CONSTANT2 * (equivalentVoltage / VDD)); //conversion formula for temperature in C (refer sensor data sheet)
    //printf("ADC Reading: %lu, Voltage: %.3f V, Temp: %.2f C\n", adcReading, equivalentVoltage, temperature);
    return temperature;
}

/**
 * @brief This function resets the SHT-AN click
 * @param void
 * @return void
 */
void SHT_Reset(void) {
    sht_RST_Clear();
    SYSTICK_DelayUs(1);
    sht_RST_Set();
}

/**
 * @brief The function ADC_ResultReadyCallback is designed to be called when an ADC (Analog-to-Digital Converter) 
     conversion is complete. It sets a flag (adcConvCompleteInterrupt) to indicate that the ADC result 
        is ready for processing
 * @param status: A 32-bit value indicating the status of the ADC conversion 
 * @param context: A pointer for user context, often used in callback mechanisms for passing user data.
 * @return void
 */
void ADC_ResultReadyCallback(uint32_t status, uintptr_t context) {
    adcConvCompleteInterrupt = true;
}

/**
 * @brief This function DAC_Write sends a 3-byte SPI command to a DAC (likely MCP48CMD21) to 
        write data to a register at a specified address.
 * @param address - The register address (5 bits, AD4:AD0).
 * @param Data - The 16-bit data to be written
 * @return void
 */
void DAC_Write(uint8_t address, uint16_t Data) {
    uint8_t data[3];
    data[0] = (uint8_t) ((address << 3)&0xF8); //Command byte for write AD4:AD3:AD2:AD1:AD0:0:0:X
    data[1] = (uint8_t) (Data >> 8);
    data[2] = (uint8_t) (Data);

    SPI_CS_Clear(); // Assert chip select (active low)
    SERCOM0_SPI_Write(data, sizeof (data)); // Transmit all 3 bytes at once
    SPI_CS_Set();

}

/**
 * @brief The POT_Wiper_Dec function sends a single-byte SPI command (0x08) to the connected device, 
          likely a digital potentiometer or DAC, to decrement the wiper position.
 * @param void
 * @return void
 */
void POT_Wiper_Dec(void) {
    uint8_t data[1];
    data[0] = 0x08; //Volatile DAC Wiper register is locked, and Volatile DAC configuration bits are unlocked

    SPI_CS_Clear();
    SERCOM0_SPI_Write(data, sizeof (data));
    SPI_CS_Set();

}

/**
 * @brief The DIGIPOT_factory function is designed to adjust a digital potentiometer (digipot) 
    wiper position by repeatedly sending a decrement command. It calls POT_Wiper_Dec() 28 times 
    (from i = 0 to i = 27), with a delay of 100 milliseconds between each command.
 * @param void
 * @return void
 */
void DIGIPOT_factory(void) {
    for (int i = 0; i <= 27; i++) {
        POT_Wiper_Dec(); //Increase Digipot value
        SYSTICK_DelayMs(HUNDRED_MILLISECS);
    }
}

/*******************************************************************************
 End of File
 */

