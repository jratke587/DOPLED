/**
 * @file DOPLED.cpp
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

#include <DOPLED.h>

bool dopled_tx_done_callback(
    rmt_channel_handle_t channel,
    const rmt_tx_done_event_data_t *edata,
    void *user_ctx)
{
  DOPLED *self = static_cast<DOPLED *>(user_ctx);
  self->_txDone = true;

  return false;
}

DOPLED::DOPLED(uint8_t pin, uint8_t timeBase_us) : DOPLED(pin, timeBase_us, RGB) {}

DOPLED::DOPLED(uint8_t pin) : DOPLED(pin, DEFAULT_TIMING_BASE_US, RGB) {}

DOPLED::DOPLED(uint8_t pin, uint8_t timeBase_us, ChannelMode channels)
{
  _pin = pin;
  _channels = channels;
  timebase = timeBase_us;
  if (timebase == 0)
  {
    timebase = DEFAULT_TIMING_BASE_US;
  }

  tx_config = {
      .loop_count = 0,
  };
  tx_config.flags.eot_level = 1;

  rmt_tx_channel_config_t tx_chan_config = {
      .gpio_num = (gpio_num_t)_pin,
      .clk_src = RMT_CLK_SRC_DEFAULT, // select source clock
      .resolution_hz = RMT_RESOLUTION_HZ,
      .mem_block_symbols = 128, // increase the block size can make the LED less flickering
      .trans_queue_depth = 4,   // set the number of transactions that can be pending in the background
  };
  ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_chan_config, &led_chan));

  ESP_ERROR_CHECK(rmt_new_dopled_encoder(&dopled_encoder));

  rmt_tx_event_callbacks_t cbs = {
      .on_trans_done = dopled_tx_done_callback,
  };

  ESP_ERROR_CHECK(rmt_tx_register_event_callbacks(led_chan, &cbs, this));
}

esp_err_t DOPLED::rmt_new_dopled_encoder(rmt_encoder_handle_t *ret_encoder)
{
  dopled_encoder_t *led_encoder = NULL;
  led_encoder = (dopled_encoder_t *)rmt_alloc_encoder_mem(sizeof(dopled_encoder_t));
  if (led_encoder == NULL)
  {
    return ESP_ERR_NO_MEM;
  }

  led_encoder->base.encode = rmt_encode_dopled;
  led_encoder->base.del = rmt_del_dopled_encoder;
  led_encoder->base.reset = rmt_dopled_encoder_reset;

  led_encoder->state = RMT_ENCODING_RESET;

  led_encoder->leading_symbol = {
      .duration0 = (timebase * PRE_PKT_L) - 1,
      .level0 = 0,
      .duration1 = 1,
      .level1 = 0,
  };
  led_encoder->ending_symbol = {
      .duration0 = (timebase * INTER_PKT_H) - 1,
      .level0 = 1,
      .duration1 = 1,
      .level1 = 1,
  };

  rmt_bytes_encoder_config_t bytes_encoder_config = {
      .bit0 = {
          .duration0 = timebase * T0H,
          .level0 = 1,
          .duration1 = timebase * T0L,
          .level1 = 0,
      },
      .bit1 = {
          .duration0 = timebase * T1H,
          .level0 = 1,
          .duration1 = timebase * T1L,
          .level1 = 0,
      },
  };
  bytes_encoder_config.flags.msb_first = true;

  ESP_ERROR_CHECK(rmt_new_bytes_encoder(&bytes_encoder_config, &led_encoder->bytes_encoder));

  rmt_copy_encoder_config_t copy_encoder_config = {};

  ESP_ERROR_CHECK(rmt_new_copy_encoder(&copy_encoder_config, &led_encoder->copy_encoder));

  *ret_encoder = &led_encoder->base;
  return ESP_OK;
}

void DOPLED::begin()
{
  if (_initialized)
    return;

  // Hold signal HIGH after data is sent to allow LEDs to light
  tx_config.flags.eot_level = 1;

  ESP_ERROR_CHECK(rmt_enable(led_chan));

  // The output stays LOW until the first transmission, so the LEDs are unpowered
  // and would miss the first packet. Send a packet the LEDs ignore (its command
  // bits do not match their complement) so the output is held HIGH afterwards
  // and the LEDs power up before real data is sent.
  static const uint8_t ignored = 0x00;
  ESP_ERROR_CHECK(rmt_transmit(led_chan, dopled_encoder, &ignored, sizeof(ignored), &tx_config));

  _initialized = true;
}

void DOPLED::end()
{
  if (!_initialized)
    return;

  // Hold signal LOW after data is sent to turn off LEDs
  tx_config.flags.eot_level = 0;

  // Transmit a dummy symbol to update the EOT level
  rmt_symbol_word_t low_symbol = {
      .duration0 = 1,
      .level0 = 0,
      .duration1 = 1,
      .level1 = 0,
  };
  rmt_transmit(led_chan, dopled_encoder, &low_symbol, sizeof(low_symbol), &tx_config);

  // Let it finish: disabling the channel mid-transmission can leave the output HIGH
  ESP_ERROR_CHECK(rmt_tx_wait_all_done(led_chan, portMAX_DELAY));
  ESP_ERROR_CHECK(rmt_disable(led_chan));
  _initialized = false;
}

void DOPLED::sendRaw(uint8_t *data, size_t size)
{
  if (!_initialized)
    return;
  if (data == NULL || size == 0)
    return;

  // Wait for previous packets to finish sending
  ESP_ERROR_CHECK(rmt_tx_wait_all_done(led_chan, portMAX_DELAY));

  // The encoder is idle now, so the inter packet gap can be changed for this packet
  setInterPacketGap(data, size);

  _txDone = false;

  ESP_ERROR_CHECK(rmt_transmit(
      led_chan,
      dopled_encoder,
      data,
      size,
      &tx_config));
}

void DOPLED::fillMatchingAddresses(uint8_t mask, uint8_t address, uint8_t r, uint8_t g, uint8_t b, uint8_t w)
{
  uint8_t pkt[7];
  pkt[0] = _setCommand;
  pkt[1] = mask;
  pkt[2] = address;
  pkt[3] = r;
  pkt[4] = g;
  pkt[5] = b;
  pkt[6] = w;

  // RGBW LEDs take the white byte last, RGB LEDs don't get it
  sendRaw(pkt, _channels == RGBW ? 7 : 6);
};

void DOPLED::writePixel(uint8_t address, uint8_t r, uint8_t g, uint8_t b, uint8_t w)
{
  fillMatchingAddresses(0xFF, address, r, g, b, w);
};

void DOPLED::fillAll(uint8_t r, uint8_t g, uint8_t b, uint8_t w)
{
  uint8_t pkt[5];
  pkt[0] = _fillCommand;
  pkt[1] = r;
  pkt[2] = g;
  pkt[3] = b;
  pkt[4] = w;

  sendRaw(pkt, _channels == RGBW ? 5 : 4);
};

void DOPLED::fillRandomGroups(uint8_t mask, uint8_t address, uint8_t r, uint8_t g, uint8_t b, uint8_t w)
{
  uint8_t pkt[6];
  pkt[0] = _randFillCommand;
  pkt[1] = ((mask & 0x0F) << 4) | (address & 0x0F);
  pkt[2] = r;
  pkt[3] = g;
  pkt[4] = b;
  pkt[5] = w;

  sendRaw(pkt, _channels == RGBW ? 6 : 5);
};

void DOPLED::drawComet(uint8_t channels, uint8_t headAddress, uint8_t addressBits, bool whiteHead, bool reverse)
{
  if (addressBits < 4)
    addressBits = 4;
  if (addressBits > 8)
    addressBits = 8;
  const uint16_t size = 1 << addressBits;
  uint8_t address = headAddress & (size - 1);

  // In reverse the LEDs count the head address down from the end of the address range
  if (reverse)
    address = size - 1 - address;

  uint8_t pkt[4];
  pkt[0] = _effectCommand;
  // control: bit 7 reverse, bit 5 white head, bits 2-0 address size class (0 = 4 bits ... 4 = 8 bits)
  pkt[1] = (reverse ? 0x80 : 0) | (whiteHead ? 0x20 : 0) | (addressBits - 4);
  pkt[2] = channels & 0x0F;
  // head position in 1/256 of the address range: the LEDs light address pos / (256 / size)
  pkt[3] = address * (256 / size);

  sendRaw(pkt, sizeof(pkt));
};

void DOPLED::setFlags(uint8_t flagByte)
{
  _setCommand = (_setCommand & 0b11111000) | (flagByte & 0b00000111);
  _fillCommand = (_fillCommand & 0b11111000) | (flagByte & 0b00000111);
  _randFillCommand = (_randFillCommand & 0b11111000) | (flagByte & 0b00000111);
  _effectCommand = (_effectCommand & 0b11111000) | (flagByte & 0b00000111);
};

void DOPLED::setConstantDuty(bool enable)
{
  _constantDuty = enable;
}

// Sets the length of the supply-on gap sent after a packet.
// Without padding this is always INTER_PKT_H. With padding, the gap is extended so the
// total supply-on time of the packet is PAD_RATIO_NUM / PAD_RATIO_DEN times its supply-off time.
void DOPLED::setInterPacketGap(const uint8_t *data, size_t size)
{
  unsigned long gapTicks = INTER_PKT_H;

  if (_constantDuty)
  {
    // Every bit switches the supply off for 1 tick, a '0' bit keeps it on for 1 tick and a '1' bit for 3
    unsigned long ones = 0;
    for (size_t i = 0; i < size; i++)
    {
      ones += __builtin_popcount(data[i]);
    }
    const unsigned long bits = size * 8;
    const unsigned long lowTicks = PRE_PKT_L + bits * T1L;
    const unsigned long highTicks = (bits - ones) * T0H + ones * T1H + INTER_PKT_H;
    // Round up so the padded ratio is never below the target
    const unsigned long paddedHighTicks = (lowTicks * PAD_RATIO_NUM + PAD_RATIO_DEN - 1) / PAD_RATIO_DEN;
    if (paddedHighTicks > highTicks)
    {
      gapTicks += paddedHighTicks - highTicks;
    }
  }

  // Split the gap over both halves of the ending symbol (each half is limited to 15 bits)
  unsigned long gap = timebase * gapTicks;
  if (gap > 2 * RMT_DURATION_MAX)
  {
    gap = 2 * RMT_DURATION_MAX;
  }
  const unsigned long first = gap - 1 > RMT_DURATION_MAX ? RMT_DURATION_MAX : gap - 1;

  dopled_encoder_t *led_encoder = __containerof(dopled_encoder, dopled_encoder_t, base);
  led_encoder->ending_symbol.duration0 = first;
  led_encoder->ending_symbol.duration1 = gap - first;
}

bool DOPLED::transmitDone()
{
  return _txDone;
}

DOPLED::~DOPLED()
{
  if (led_chan)
  {
    if (_initialized)
    {
      rmt_disable(led_chan);
    }
    rmt_del_channel(led_chan);
  }
  if (dopled_encoder)
  {
    rmt_del_encoder(dopled_encoder);
  }
}
