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
     */
    enum ChannelMode : uint8_t
    {
        RGB,  ///< Red, green and blue: color commands send 3 color bytes.
        RGBW, ///< Red, green, blue and white: color commands send a 4th byte for white.
    };
    /**
     * @brief Color channel bits for fillChannels() and fillChannelsWithHead().
     */
    enum ChannelBits : uint8_t
    {
        CHANNEL_RED = 0b1000,   ///< Red channel
        CHANNEL_GREEN = 0b0100, ///< Green channel
        CHANNEL_BLUE = 0b0010,  ///< Blue channel
        CHANNEL_WHITE = 0b0001, ///< White channel (RGBW LEDs)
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
     */
    DOPLED(uint8_t pin, uint8_t timeBase_us);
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
     * @brief Creates a DOPLED Object with a specific timebase and color channels.
     *
     * The timebase defines the width of each pulse. Different LEDs may tolerate
     * different timings. Lower timings allow faster updates but may not work
     * with all LEDs. Tested RGBW strings use 50us.
     *
     * RGBW LEDs take a 4th color byte for the white channel at the end of every
     * set, fill and random fill command. RGBW strings also accept RGB commands.
     *
     * Ex: DOPLED myString(LED_PIN, 50, DOPLED::RGBW);
     *
     * @param pin ESP32 output pin
     * @param timeBase_us Timebase in microseconds
     * @param channels DOPLED::RGB or DOPLED::RGBW
     */
    DOPLED(uint8_t pin, uint8_t timeBase_us, ChannelMode channels);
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
     * @param w White value (0-255, default 0). Only sent to RGBW LEDs, ignored for RGB LEDs.
     */
    void fillMatchingAddresses(uint8_t mask, uint8_t address, uint8_t r, uint8_t g, uint8_t b, uint8_t w = 0);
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
     * @param w White value (0-255, default 0). Only sent to RGBW LEDs, ignored for RGB LEDs.
     */
    void writePixel(uint8_t address, uint8_t r, uint8_t g, uint8_t b, uint8_t w = 0);
    /**
     * @brief Fills all pixels with a specific color.
     *
     * @note Blocks if a previous transmission is still in progress.
     * Use transmitDone() to avoid blocking.
     *
     * @param r Red value (0-255)
     * @param g Green value (0-255)
     * @param b Blue value (0-255)
     * @param w White value (0-255, default 0). Only sent to RGBW LEDs, ignored for RGB LEDs.
     */
    void fillAll(uint8_t r, uint8_t g, uint8_t b, uint8_t w = 0);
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
     * @param w White value (0-255, default 0). Only sent to RGBW LEDs, ignored for RGB LEDs.
     */
    void fillRandomGroups(uint8_t mask, uint8_t address, uint8_t r, uint8_t g, uint8_t b, uint8_t w = 0);
    /**
     * @brief Fills all pixels with a fixed brightness color made of whole channels.
     *
     * @note Blocks if a previous transmission is still in progress.
     * Use transmitDone() to avoid blocking.
     *
     * @details
     * Each channel is either off or on at a fixed medium brightness chosen by
     * the LEDs, so only 15 colors are possible. Uses the LEDs' effect command
     * (0x60), which the original controllers use for some built in effects.
     *
     * Ex: fillChannels(DOPLED::CHANNEL_RED | DOPLED::CHANNEL_BLUE) - set all pixels to purple.
     *
     * Ex: fillChannels(0) - turn all pixels off.
     *
     * @param channels Channels to turn on, a combination of ChannelBits.
     */
    void fillChannels(uint8_t channels);
    /**
     * @brief Fills all pixels like fillChannels() and sets one pixel to white.
     *
     * @note Blocks if a previous transmission is still in progress.
     * Use transmitDone() to avoid blocking.
     *
     * @details
     * All pixels show the channels color (see fillChannels()), except the pixel
     * at the given address, which shows white. The LEDs do not animate on their
     * own: send this command repeatedly with a changing address to move the
     * white pixel. Uses the LEDs' effect command (0x60), which the original
     * controllers use for a chase effect.
     *
     * The LEDs compare the lowest addressBits bits (4-8) of their own address
     * with the head address. The default of 8 compares the full address and
     * works on any string. Fewer bits are only needed for:
     *
     * - Mirror: the address is counted down from 2^addressBits - 1. Use the
     *   fewest bits that cover the string, e.g. 5 bits (0-31) for 25 addresses,
     *   otherwise the mirrored address may not exist on the string.
     *
     * - Wrapping: addresses that differ only in the higher bits light together.
     *   With 4 bits, a string with 25 addresses lights both address 5 and 21
     *   (16 + 5) for address 5.
     *
     * Ex: fillChannelsWithHead(DOPLED::CHANNEL_BLUE, 10) - blue string with
     * a white pixel at address 10.
     *
     * Ex: fillChannelsWithHead(DOPLED::CHANNEL_BLUE, 0, 5, true) - white pixel
     * at address 31 (5 address bits cover addresses 0-31).
     *
     * @param channels Channels to turn on for all other pixels, a combination of ChannelBits.
     * @param address Address of the white pixel. Only the lowest addressBits bits are used.
     * @param addressBits Number of address bits the LEDs compare (4-8, clamped, default 8).
     * @param mirror Count the address down from the end of the address range
     *               (2^addressBits - 1 - address) instead of up from 0.
     */
    void fillChannelsWithHead(uint8_t channels, uint8_t address, uint8_t addressBits = 8, bool mirror = false);
    /**
     * @brief Sets the flag bits (last 3 bits) of every command byte.
     *
     * @warning Not recommended for use. Non-zero flags appear to enable a high
     * power mode that can overload the power supply if used improperly.
     *
     * @details
     * The manufacturer labels these bits 'ele'. Their meaning is not documented;
     * the behavior below is inferred from testing and reverse engineering.
     *
     * Any non-zero value (all bits appear to behave the same) appears to make
     * every LED run at about twice its normal brightness and to roughly double
     * the current drawn by the string, even when all LEDs are off. The mode
     * appears to be global: all LEDs take it from the most recent valid command,
     * even one addressed to other LEDs, and keep it until a command with
     * different flags is received.
     *
     * If the power supply is not rated for the extra current, it can be
     * overloaded and the string may stop responding until it is powered off.
     *
     * The original controllers use a factory set value, 0 on tested units.
     * On some strings the flags have no visible effect.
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
     * For RGBW LEDs: set/write 236, fill 170 and random fill 203.
     * Effect commands (fillChannels, fillChannelsWithHead) take 137.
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
    uint8_t _effectCommand = 0b01100000;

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