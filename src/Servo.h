#include "hardware/pwm.h"
#include "hardware/gpio.h"

const int minServoTime = 500;
const int maxServoTime = 2300;

class Servo
{
public:
    Servo(uint8_t gpio)
        : _gpio(gpio),
          _slice(pwm_gpio_to_slice_num(gpio)),
          _chan(pwm_gpio_to_channel(gpio))
    {
        gpio_set_function(_gpio, GPIO_FUNC_PWM);
        // Raspberry Pico default system clock is 125Mhz.
        // We divide by 125 for 1us resolution.
        pwm_set_clkdiv(_slice, 125);
        // This determines the pwm period. We divide by 20,000 for 50 Hz
        // PWM cycle. This allowed value here is in the range [0, 65535].
        pwm_set_wrap(_slice, 20000 - 1);
        setPulseWidthUs(minServoTime);
    }

    void setEnabled(bool enabled)
    {
        pwm_set_enabled(_slice, enabled);
    }

    void setPulseWidthUs(uint16_t pw_us)
    {
        pwm_set_chan_level(_slice, _chan, pw_us - 1);
        lastPulseWidth = pw_us;
    }

    bool setAngle(float angle)
    {
        uint16_t pulseWidth = (angle / 180) * (maxServoTime - minServoTime) + minServoTime;
        if (pulseWidth != lastPulseWidth)
        {
            setPulseWidthUs(pulseWidth);
            return true;
        }
        return false;
    }

private:
    const uint _gpio;
    const uint _slice;
    const uint _chan;
    uint lastPulseWidth;
};
