/**
 * @file DOPLED.h
 * @brief Driver for Data Over Power addressable LEDs.
 *
 * See https://github.com/jratke587/DOPLED for more information on supported hardware and usage.
 *
 * @note This library only supports ESP32 microcontrollers.
 *
 * @author John Ratke
 * @date 2025
 * @license MIT
 */

#ifndef DOPLED_H
#define DOPLED_H

#include "Arduino.h"
#include "driver/rmt_tx.h"

/**
 * @class DOPLED
 * @brief Driver for Data Over Power addressable LEDs.
 *
 * @note This library only supports ESP32 microcontrollers.
 */
class DOPLED
{
public:
    /**
     * @brief Color channels of the LEDs.
     *
     * @details
     * RGBW strings (e.g. some Minetom strings with warm white LEDs) take a 4th
     * color byte for the white channel at the end of every set, fill and random
     * fill command. RGBW objects send this byte with every color command: the
     * RGB methods send white = 0 and the RGBW overloads send the given value.
     *
     * RGB objects (default) send no white byte and ignore the white value of
     * the RGBW overloads. RGBW strings also accept RGB commands, so RGB can be
     * used with them when the white channel is not needed.
     */
    enum ChannelMode : uint8_t
    {
        RGB,  ///< Red, green and blue (default)
        RGBW, ///< Red, green, blue and white
    };
    /**
     * @brief Creates a DOPLED Object with a specific timebase.
     *
     * The timebase defines the width of each pulse. Different LEDs may tolerate
     * different timings. Typical value is 70-120us. Lower timings allow faster
     * updates but may not work with all LEDs.
     *
     * @param pin ESP32 output pin
     * @param timeBase_us Timebase in microseconds (default: 70us)
     * @param channels RGB or RGBW LEDs (default: RGB). See ChannelMode.
     */
    DOPLED(uint8_t pin, uint8_t timeBase_us, ChannelMode channels = RGB);
    /**
     * @brief Creates a DOPLED Object for RGB or RGBW LEDs.
     *
     * @note Uses a default timebase of 70 us.
     * @see DOPLED(uint8_t, uint8_t, ChannelMode)
     *
     * Ex: DOPLED myString(LED_PIN, DOPLED::RGBW);
     *
     * @param pin ESP32 output pin
     * @param channels RGB or RGBW LEDs. See ChannelMode.
     */
    DOPLED(uint8_t pin, ChannelMode channels);
    /**
     * @brief Creates a DOPLED Object.
     *
     * @note Uses a default timebase of 70 us.
     * @see DOPLED(uint8_t, uint8_t)
     *
     * @param pin ESP32 output pin
     */
    DOPLED(uint8_t pin);
    /**
     * @note Must be called before sending any data to the LEDs.
     * Calling any write or fill method before begin() will result in no output.
     *
     * @brief Enables the ESP32's RMT output.
     */
    void begin();
    /**
     * @brief Disables the ESP32's RMT output and set the pin LOW.
     *
     * DOP LEDs use the same amount of power when displaying black as when displaying white.
     * Call this method when the LEDs are off for long duations to reduce power consumption.
     */
    void end();
    /**
     * @warning Advanced functionality.
     * Improper usage may cause undefined or undocumented behavior.
     *
     * @note Blocks if a previous transmission is still in progress.
     * Use transmitDone() to avoid blocking.
     *
     * @param data Byte array containing the raw data to be sent.
     * @param size Size of the byte array.
     */
    void sendRaw(uint8_t *data, size_t size);
    /**
     * Sets a group of pixels according to the mask and address.
     *
     * @note Blocks if a previous transmission is still in progress.
     * Use transmitDone() to avoid blocking.
     * 
     * @details
     * The mask determines which bits of the pixel address are checked by
     * the LEDs. Pixels matching the specified bits will be set.
     *
     * Ex: fillMatchingAddresses(0b00000011, 0, 255, 0, 0) - set pixels 0, 4, 8, 12, etc. to red.
     *
     * Ex: fillMatchingAddresses(0b11111000, 0, 0, 0, 255) - set pixels 0-7 to blue.
     *
     * Ex: fillMatchingAddresses(0b00000010, 0, 0, 255, 0) - set alternating groups of 2 to green.
     *
     * @param mask 8-bit bitmask indicating which address bits will be checked.
     * @param address 8-bit address of the first pixel to be set.
     * @param r Red value (0-255)
     * @param g Green value (0-255)
     * @param b Blue value (0-255)
     */
    void fillMatchingAddresses(uint8_t mask, uint8_t address, uint8_t r, uint8_t g, uint8_t b);
    /**
     * @brief RGBW version of fillMatchingAddresses().
     *
     * @note The white value is only sent by RGBW objects (see ChannelMode).
     * RGB objects ignore it.
     * @see fillMatchingAddresses(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
     *
     * @param mask 8-bit bitmask indicating which address bits will be checked.
     * @param address 8-bit address of the first pixel to be set.
     * @param r Red value (0-255)
     * @param g Green value (0-255)
     * @param b Blue value (0-255)
     * @param w White value (0-255)
     */
    void fillMatchingAddresses(uint8_t mask, uint8_t address, uint8_t r, uint8_t g, uint8_t b, uint8_t w);
    /**
     * @brief Sets a specific pixel to a specific color.
     *
     * @note Blocks if a previous transmission is still in progress.
     * Use transmitDone() to avoid blocking.
     *
     * @param address 8-bit address of the pixel to be set.
     * @param r Red value (0-255)
     * @param g Green value (0-255)
     * @param b Blue value (0-255)
     */
    void writePixel(uint8_t address, uint8_t r, uint8_t g, uint8_t b);
    /**
     * @brief RGBW version of writePixel().
     *
     * @note The white value is only sent by RGBW objects (see ChannelMode).
     * RGB objects ignore it.
     * @see writePixel(uint8_t, uint8_t, uint8_t, uint8_t)
     *
     * @param address 8-bit address of the pixel to be set.
     * @param r Red value (0-255)
     * @param g Green value (0-255)
     * @param b Blue value (0-255)
     * @param w White value (0-255)
     */
    void writePixel(uint8_t address, uint8_t r, uint8_t g, uint8_t b, uint8_t w);
    /**
     * @brief Fills all pixels with a specific color.
     *
     * @note Blocks if a previous transmission is still in progress.
     * Use transmitDone() to avoid blocking.
     *
     * @param r Red value (0-255)
     * @param g Green value (0-255)
     * @param b Blue value (0-255)
     */
    void fillAll(uint8_t r, uint8_t g, uint8_t b);
    /**
     * @brief RGBW version of fillAll().
     *
     * @note The white value is only sent by RGBW objects (see ChannelMode).
     * RGB objects ignore it.
     * @see fillAll(uint8_t, uint8_t, uint8_t)
     *
     * @param r Red value (0-255)
     * @param g Green value (0-255)
     * @param b Blue value (0-255)
     * @param w White value (0-255)
     */
    void fillAll(uint8_t r, uint8_t g, uint8_t b, uint8_t w);
    /**
     * @brief Creates random groups and sets them to a specific color.
     *
     * @note Blocks if a previous transmission is still in progress.
     * Use transmitDone() to avoid blocking.
     *
     * @details
     * The mask and address specify which groups of LEDs will be set.
     * The groups are decided on the fly by the LEDs when the first random command
     * is executed. The same group can be addressed multiple times using the same
     * mask and address.
     * Sending a fillAll command will reset the random groups.
     *
     * Only the last 4 bits of the mask and address are used.
     *
     * Ex:
     *
     *    fillRandomGroups(0b0001, 0b0000, 255, 0, 0); - Sets random 50% of the string to red.
     *
     *    fillRandomGroups(0b0001, 0b0001, 0, 255, 0); - Sets the other 50% to green.
     *
     * See example project Random for more examples.
     *
     * @param mask 4-bit bitmask indicating which group bits will be checked.
     * @param address 4-bit address indicating the group to be addressed.
     * @param r Red value (0-255)
     * @param g Green value (0-255)
     * @param b Blue value (0-255)
     */
    void fillRandomGroups(uint8_t mask, uint8_t address, uint8_t r, uint8_t g, uint8_t b);
    /**
     * @brief RGBW version of fillRandomGroups().
     *
     * @note The white value is only sent by RGBW objects (see ChannelMode).
     * RGB objects ignore it.
     * @see fillRandomGroups(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t)
     *
     * @param mask 4-bit bitmask indicating which group bits will be checked.
     * @param address 4-bit address indicating the group to be addressed.
     * @param r Red value (0-255)
     * @param g Green value (0-255)
     * @param b Blue value (0-255)
     * @param w White value (0-255)
     */
    void fillRandomGroups(uint8_t mask, uint8_t address, uint8_t r, uint8_t g, uint8_t b, uint8_t w);
    /**
     * @warning Advanced functionality.
     * Improper usage may cause undefined or undocumented behavior.
     *
     * Sets the last 3 bits of the command byte, which are configurable flags.
     * It is not known what these flags do, but they are included for completeness.
     *
     * @param flagByte 3-bit value containing the flags to use.
     */
    void setFlags(uint8_t flagByte);
    /**
     * @brief Enables or disables constant duty cycle padding.
     *
     * @details
     * The LEDs are powered by the data line, so every packet dims them slightly.
     * How much depends on the packet content: a '0' bit keeps the supply on for
     * 1 timebase and a '1' bit for 3, but both switch it off for 1 timebase.
     * When packets are sent back to back (e.g. while animating), the brightness
     * therefore changes with the colors and addresses being sent.
     *
     * With padding enabled, the supply-on time after each packet is extended so
     * every packet has the same on/off ratio (25:8, slightly above the worst
     * case of an unpadded packet). All packets then dim the LEDs by the same
     * amount (~24%) regardless of their content.
     *
     * For constant brightness, also keep sending packets when nothing changes
     * (for example by re-sending the current colors), otherwise the LEDs get
     * brighter whenever the line is idle. See example project ConstantBrightness.
     *
     * Padding makes packets longer: a padded set/write command always takes
     * 203 timebases (~14.2ms at 70us), a fill 137 and a random fill 170.
     * With RGBW LEDs: set/write 236, fill 170 and random fill 203.
     * Disabled by default.
     *
     * @param enable true to pad every packet to a constant duty cycle.
     */
    void setConstantDuty(bool enable);
    /**
     * @brief Checks if the previous transmission has completed.
     *
     * If this method returns false, calling any command that sends
     * data will block until the previous transmission has finished.
     *
     * @return true if no transmission is in progress, false otherwise.
     */
    bool transmitDone();
    /**
     * Destructor for the DOPLED class.
     * Cleans up the RMT channel and encoder.
     */
    ~DOPLED();

private:
    static const unsigned long RMT_RESOLUTION_HZ = 1000000;
    static const unsigned int RMT_TICK_US = (RMT_RESOLUTION_HZ / 1000000);

    static const unsigned int DEFAULT_TIMING_BASE_US = 70;

    static const unsigned int T0L = 1 * RMT_TICK_US;
    static const unsigned int T0H = 1 * RMT_TICK_US;
    static const unsigned int T1L = 1 * RMT_TICK_US;
    static const unsigned int T1H = 3 * RMT_TICK_US;
    static const unsigned int PRE_PKT_L = 1 * RMT_TICK_US;
    static const unsigned int INTER_PKT_H = 7 * RMT_TICK_US;

    // constant duty padding: supply-on time / supply-off time of every padded packet.
    // Worst case unpadded ratios are 3.08 (set, all ones), 3.10 (random fill) and 3.12 (fill),
    // so 25/8 = 3.125 is reachable for every packet by only extending the inter packet gap.
    // RGBW packets (one byte longer) have worst cases of 3.07, 3.08 and 3.10.
    static const unsigned int PAD_RATIO_NUM = 25;
    static const unsigned int PAD_RATIO_DEN = 8;
    // maximum duration of one half of an RMT symbol (15 bit field)
    static const unsigned int RMT_DURATION_MAX = 32767;

    unsigned int timebase;
    bool _constantDuty = false;
    ChannelMode _channels = RGB;

    void setInterPacketGap(const uint8_t *data, size_t size);

    uint8_t _setCommand = 0b00110000;
    uint8_t _fillCommand = 0b00011000;
    uint8_t _randFillCommand = 0b01001000;

    struct dopled_encoder_t
    {
        rmt_encoder_t base;
        rmt_encoder_t *bytes_encoder;
        rmt_encoder_t *copy_encoder;
        int state;

        rmt_symbol_word_t leading_symbol;
        rmt_symbol_word_t ending_symbol;
    };

    uint8_t _pin;
    bool _initialized = false;
    bool _txDone = true;
    rmt_channel_handle_t led_chan = NULL;
    rmt_encoder_handle_t dopled_encoder = NULL;
    rmt_transmit_config_t tx_config;

    static size_t rmt_encode_dopled(
        rmt_encoder_t *encoder,
        rmt_channel_handle_t channel,
        const void *primary_data,
        size_t data_size,
        rmt_encode_state_t *ret_state)
    {
        dopled_encoder_t *led_encoder = __containerof(encoder, dopled_encoder_t, base);
        rmt_encoder_handle_t bytes_encoder = led_encoder->bytes_encoder;
        rmt_encoder_handle_t copy_encoder = led_encoder->copy_encoder;
        rmt_encode_state_t session_state = RMT_ENCODING_RESET;
        rmt_encode_state_t state = RMT_ENCODING_RESET;
        size_t encoded_symbols = 0;
        switch (led_encoder->state)
        {
        case 0: // leading symbol
            encoded_symbols += copy_encoder->encode(
                copy_encoder,
                channel,
                &led_encoder->leading_symbol,
                sizeof(rmt_symbol_word_t),
                &session_state);
            if (session_state & RMT_ENCODING_COMPLETE)
            {
                led_encoder->state = 1; // we can only switch to the next state when the current encoder finished
            }
            if (session_state & RMT_ENCODING_MEM_FULL)
            {
                state = RMT_ENCODING_MEM_FULL;
                goto out; // yield if there is no free space to put other encoding artifacts
            }
        // fall-through
        case 1: // send data
            encoded_symbols += bytes_encoder->encode(bytes_encoder, channel, primary_data, data_size, &session_state);
            if (session_state & RMT_ENCODING_COMPLETE)
            {
                led_encoder->state = 2; // switch to next state when current encoding session finished
            }
            if (session_state & RMT_ENCODING_MEM_FULL)
            {
                state = RMT_ENCODING_MEM_FULL;
                goto out; // yield if there is no free space to put other encoding artifacts
            }
        // fall-through
        case 2: // send reset code
            encoded_symbols += copy_encoder->encode(
                copy_encoder,
                channel,
                &led_encoder->ending_symbol,
                sizeof(rmt_symbol_word_t),
                &session_state);
            if (session_state & RMT_ENCODING_COMPLETE)
            {
                led_encoder->state = RMT_ENCODING_RESET; // back to the initial encoding session
                state = RMT_ENCODING_COMPLETE;           // telling the caller the encoding has finished
            }
            if (session_state & RMT_ENCODING_MEM_FULL)
            {
                state = RMT_ENCODING_MEM_FULL;
                goto out; // yield if there is no free space to put other encoding artifacts
            }
        }
    out:
        *ret_state = state;
        return encoded_symbols;
    }

    static esp_err_t rmt_del_dopled_encoder(rmt_encoder_t *encoder)
    {
        dopled_encoder_t *led_encoder = __containerof(encoder, dopled_encoder_t, base);
        rmt_del_encoder(led_encoder->bytes_encoder);
        rmt_del_encoder(led_encoder->copy_encoder);
        free(led_encoder);
        return ESP_OK;
    }

    static esp_err_t rmt_dopled_encoder_reset(rmt_encoder_t *encoder)
    {
        dopled_encoder_t *led_encoder = __containerof(encoder, dopled_encoder_t, base);
        rmt_encoder_reset(led_encoder->bytes_encoder);
        rmt_encoder_reset(led_encoder->copy_encoder);
        led_encoder->state = RMT_ENCODING_RESET;
        return ESP_OK;
    }

    esp_err_t rmt_new_dopled_encoder(rmt_encoder_handle_t *ret_encoder);

    friend bool dopled_tx_done_callback(
        rmt_channel_handle_t,
        const rmt_tx_done_event_data_t *,
        void *);
};

#endif