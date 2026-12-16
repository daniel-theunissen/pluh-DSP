#include "audio.h"
#include "tusb.h"

#define FRAMES (CFG_TUD_AUDIO_FUNC_1_SAMPLE_RATE / 1000) /* frames per 1 ms USB frame */
#define HALFWORDS_PER_FRAME 4                            /* L + R, 32 bits each */
#define HALF_BUF            (FRAMES * HALFWORDS_PER_FRAME)
#define RING_SIZE 4096

static uint16_t rx[HALF_BUF * 2];
static volatile int32_t l_peak;
static volatile uint32_t cb_calls, cb_sent, ring_empty;
static int32_t ring_buf[RING_SIZE];
static volatile uint32_t ring_head;
static volatile uint32_t ring_tail;

void audio_init(I2S_HandleTypeDef *hi2s)
{
    /* For 24/32-bit formats HAL counts Size in 32-bit samples */
    HAL_I2S_Receive_DMA(hi2s, rx, sizeof(rx) / sizeof(uint32_t));
}

static inline void ring_put(int32_t v)  // called from the DMA callbacks
{
    uint32_t h = ring_head;
    if (((h + 1) & (RING_SIZE - 1)) == ring_tail) return;  // full: drop the sample
    ring_buf[h] = v;
    ring_head   = (h + 1) & (RING_SIZE - 1);
}

static inline uint32_t ring_count(void)  // samples waiting
{ return (ring_head - ring_tail) & (RING_SIZE - 1); }

static inline uint32_t ring_get(int32_t *dst, uint32_t max)  // called from the main loop
{
    uint32_t n = ring_count();
    if (n > max) n = max;
    uint32_t t = ring_tail;
    for (uint32_t i = 0; i < n; i++) {
        dst[i] = ring_buf[t];
        t      = (t + 1) & (RING_SIZE - 1);
    }
    ring_tail = t;
    return n;
}

static void push_half(const uint16_t *p)  // p = start of one half-buffer
{
    int32_t peak = 0;
    for (int i = 0; i < FRAMES; i++) {
        // left word = first two halfwords of each frame (high half first)
        int32_t l = (int32_t)(((uint32_t)p[HALFWORDS_PER_FRAME * i] << 16) |
                              p[HALFWORDS_PER_FRAME * i + 1]);
        ring_put(l);  // sent to USB as is (24 bits MSB-aligned)
        int32_t a = (l < 0 ? -(l >> 8) : (l >> 8));
        if (a > peak) peak = a;
    }
    l_peak = peak;
}

void HAL_I2S_RxHalfCpltCallback(I2S_HandleTypeDef *h)
{ push_half(&rx[0]); }
void HAL_I2S_RxCpltCallback(I2S_HandleTypeDef *h)
{ push_half(&rx[HALF_BUF]); }

bool tud_audio_tx_done_isr(uint8_t rhport, uint16_t n_bytes_sent, uint8_t func_id, uint8_t ep_in,
                           uint8_t cur_alt_setting)
{
    (void)rhport;
    (void)n_bytes_sent;
    (void)func_id;
    (void)ep_in;
    (void)cur_alt_setting;
    cb_calls++;
    uint32_t fill = ring_count();
    uint32_t want = FRAMES;
    if (fill > (FRAMES * 2 + FRAMES / 2))
        want = FRAMES + 1;
    else if (fill < (FRAMES * 2 - FRAMES / 2))
        want = FRAMES - 1;
    int32_t tmp[FRAMES + 1];
    uint32_t n = ring_get(tmp, want);
    if (n) {
        tud_audio_write(tmp, n * sizeof tmp[0]);
        cb_sent += n;
    } else {
        ring_empty++;
    }
    return true;
}

bool tud_audio_set_itf_cb(uint8_t rhport, tusb_control_request_t const *p_request)
{
    (void)rhport;
    if (p_request->wValue != 0) {  // alternate setting != 0: streaming starts
        ring_tail = ring_head;     // drop old samples
    }
    return true;
}
