/*
 * temp_sensor.c: Starter code for ECE 266 Lab 6, spring 2024
 *
 * Temperature sensor module
 *
 * Created by Zhao Zhang, fall 2025
 * Last update: Oct. 18, 2024
 */

#include "RAS.h"
#include "math.h"

/*
 * Global declarations
 */

// RAS sensor reading states
typedef struct {
    Event *callback_event;      // the callback event for data processing
    uint32_t raw_data;          // the raw reading from the ADC connected to the sensor
    bool new_input;             // if any new data input is ready
} RASSensorState;

RASSensorState RAS_sensor;

/*
 * Initialize ADC to use Tiva C's internal temperature sensor
 *
 * Resources: ADC0, sequence #0, special channel TS (temperature sensor)
 * Configurations: processor trigger, interrupt enabled, use step 0 only
 */
void RASInit()
{
    // Initialize sensor state in memory
    RAS_sensor.callback_event = NULL;
    RAS_sensor.new_input = false;

    // Enable the ADC0 peripheral
    SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0);

    // Configure ADC0's sequencer #1
    ADCSequenceConfigure(ADC0_BASE, 1 /* sequencer */, ADC_TRIGGER_PROCESSOR, 1 /* priority */);

    // Configure step 0 of sequencer 0 to use the temperature sensor, with
    // interrupt enable, as the end of the sequence
    ADCSequenceStepConfigure(ADC0_BASE, 1 /* sequencer */, 0 /* step */,
                             ADC_CTL_CH7 | ADC_CTL_IE | ADC_CTL_END);

    // Configure the interrupt system for temperature sensor
    ADCIntRegister(ADC0_BASE, 1 /* sequencer */, RASSensorISR);
    ADCIntEnable(ADC0_BASE, 1 /* sequencer */);

    // Enable ADC0, sequencer 1
    ADCSequenceEnable(ADC0_BASE, 1 /* sequencer */);
}

/*
 * Trigger temperature reading
 */
void RASTriggerReading()
{
    // Trigger the sampling
    ADCProcessorTrigger(ADC0_BASE, 1 /* sequencer */);
}

/*
 * Check if any new data is ready (for I/O polling)
 */
bool RASDataReady()
{
    return RAS_sensor.new_input;
}

/*
 * Read the current input from the temperature sensor
 */
float RASDataRead(){
    float ras_value = (float)RAS_sensor.raw_data * 180.0 / 2048.0;
    //float ras_value = floor((RAS_sensor.raw_data / 180) * 4096.0);

    // Mark data as read
    RAS_sensor.new_input = false;

    return ras_value;
}
/*
 * Set callback event for temperature sensor ISR
 */
void RASEventRegister(Event *event)
{
    RAS_sensor.callback_event = event;
}

/*
 * The ISR function: Read the data, mark data ready flag, and
 * schedule the callback event
 */
void RASSensorISR()
{
    // Get the data
    ADCSequenceDataGet(ADC0_BASE, 1 /* sequencer */,
                       &RAS_sensor.raw_data /* pointer to data buffer */);

    // Set the flag for new data ready
    RAS_sensor.new_input = true;

    // Schedule a data processing event
    EventSchedule(RAS_sensor.callback_event, EventGetCurrentTime());

    // IMPORTANT: Clear the interrupt flag
    ADCIntClear(ADC0_BASE, 1 /* sequencer */);
}
