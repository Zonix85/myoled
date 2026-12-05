#include <linux/types.h>
#include <linux/i2c.h>
#include <linux/mutex.h>
#include <linux/miscdevice.h>
#include <linux/kref.h>
#ifndef MYOLED_H
#define MYOLED_H

#define SSD1306_CONTROL_CMD       0x00
#define SSD1306_CONTROL_DATA      0x40

#define SSD1306_DISPLAY_OFF       0xAE
#define SSD1306_DISPLAY_ON        0xAF

#define SSD1306_DISPLAY_RAM       0xA4
#define SSD1306_DISPLAY_ALL_ON    0xA5

#define SSD1306_DISPLAY_NORMAL    0xA6
#define SSD1306_DISPLAY_INVERT    0xA7

#define SSD1306_SET_CONTRAST       0x81
#define SSD1306_SET_CHARGE_PUMP    0x8D
#define SSD1306_SET_MEMORY_MODE    0x20
#define SSD1306_SET_MULTIPLEX      0xA8
#define SSD1306_SET_OFFSET         0xD3
#define SSD1306_SET_CLOCK          0xD5
#define SSD1306_SET_PRECHARGE      0xD9
#define SSD1306_SET_COM_PINS       0xDA
#define SSD1306_SET_VCOMH          0xDB
#define SSD1306_SET_START_LINE     0x40
#define SSD1306_SEG_REMAP          0xA1
#define SSD1306_COM_SCAN_DEC       0xC8
#define SSD1306_SCROLL_OFF         0x2E

#define MYOLED_WIDTH              128
#define MYOLED_HEIGHT             64
#define MYOLED_PAGES              (MYOLED_HEIGHT / 8)

#define MYOLED_FB_SIZE            \
    (MYOLED_WIDTH * MYOLED_PAGES)

#define MYOLED_DATA_CHUNK         16

#define SSD1306_SET_COLUMN_ADDR   0x21
#define SSD1306_SET_PAGE_ADDR     0x22



struct myoled_dev {

    struct i2c_client *client;

    struct mutex lock;
    struct kref refcount;

    struct miscdevice miscdev;

    u32 width;
    u32 height;

    u8 *framebuffer;
    size_t fb_size;

    bool powered;
    bool disconnected;
};


#endif
