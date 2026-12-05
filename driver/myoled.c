
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/i2c.h>
#include <linux/of.h>
#include <linux/slab.h>
#include <linux/property.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/kref.h>
#include <linux/miscdevice.h>
#include <linux/container_of.h>
#include "myoled.h"

static int myoled_fb_flush(struct myoled_dev *oled);

static const struct of_device_id myoled_of_match[] = {
    { .compatible = "custom,myoled" },
    { }
};

MODULE_DEVICE_TABLE(of, myoled_of_match);

static int myoled_parse_dt(struct myoled_dev *oled)
{
    struct device *dev = &oled->client->dev;
    int ret;

    ret = device_property_read_u32(
        dev, "width", &oled->width
    );

    if (ret)
        return ret;

    ret = device_property_read_u32(
        dev, "height", &oled->height
    );

    if (ret)
        return ret;

    /* Only support 128x64 for now */
    if (oled->width != 128 ||
        oled->height != 64)
        return -EINVAL;

    oled->fb_size =
        oled->width * (oled->height / 8);

    dev_info(dev,
             "Display resolution: %ux%u\n",
             oled->width,
             oled->height);

    return 0;
}


static int myoled_fb_init(struct myoled_dev *oled)
{
    oled->framebuffer = kzalloc(
        oled->fb_size,
        GFP_KERNEL
    );

    if (!oled->framebuffer)
        return -ENOMEM;

    return 0;
}

static void myoled_free(struct kref *ref)
{
    struct myoled_dev *oled;

    oled = container_of(
        ref,
        struct myoled_dev,
        refcount
    );

    kfree(oled->framebuffer);

    mutex_destroy(&oled->lock);

    kfree(oled);
}

static int myoled_open(
    struct inode *inode,
    struct file *file)
{
    struct miscdevice *misc;
    struct myoled_dev *oled;
    int ret;

    misc = file->private_data;

    oled = container_of(
        misc,
        struct myoled_dev,
        miscdev
    );

    mutex_lock(&oled->lock);

    if (oled->disconnected) {
        ret = -ENODEV;
        goto out;
    }

    ret = nonseekable_open(inode, file);

    if (ret)
        goto out;

    kref_get(&oled->refcount);

    file->private_data = oled;

out:
    mutex_unlock(&oled->lock);

    return ret;
}

static int myoled_release(
    struct inode *inode,
    struct file *file)
{
    struct myoled_dev *oled;

    oled = file->private_data;

    kref_put(
        &oled->refcount,
        myoled_free
    );

    return 0;
}


static ssize_t myoled_write(
    struct file *file,
    const char __user *buf,
    size_t count,
    loff_t *offset)
{
    struct myoled_dev *oled;
    u8 *data;
    ssize_t ret;

    oled = file->private_data;

    /* Require one complete framebuffer */

    if (count != oled->fb_size)
        return -EINVAL;

    /* Copy userspace buffer safely */

    data = memdup_user(buf, count);

    if (IS_ERR(data))
        return PTR_ERR(data);

    /* Protect device state */

    mutex_lock(&oled->lock);

    if (oled->disconnected) {
        ret = -ENODEV;
        goto out;
    }

    /* Update our framebuffer */

    memcpy(
        oled->framebuffer,
        data,
        count
    );

    /* Transfer framebuffer to hardware */

    ret = myoled_fb_flush(oled);

    if (!ret)
        ret = count;

out:
    mutex_unlock(&oled->lock);

    kfree(data);

    return ret;
}


static const struct file_operations myoled_fops = {

    .owner   = THIS_MODULE,

    .open    = myoled_open,

    .release = myoled_release,

    .write   = myoled_write,

};

static int myoled_register_chrdev(
    struct myoled_dev *oled)
{
    oled->miscdev.minor = MISC_DYNAMIC_MINOR;

    oled->miscdev.name = "myoled";

    oled->miscdev.fops = &myoled_fops;

    oled->miscdev.parent = &oled->client->dev;

    oled->miscdev.mode = 0600;

    return misc_register(&oled->miscdev);
}

static void myoled_unregister_chrdev(
    struct myoled_dev *oled)
{
    misc_deregister(&oled->miscdev);
}

static int myoled_i2c_send(
    struct i2c_client *client,
    const u8 *buf,
    size_t len)
{
    int ret;

    ret = i2c_master_send(client, buf, len);

    if (ret < 0)
        return ret;

    if (ret != len)
        return -EIO;

    return 0;
}


static int myoled_send_cmd(
    struct i2c_client *client,
    u8 cmd)
{
    u8 buffer[2] = {
        SSD1306_CONTROL_CMD,
        cmd
    };

    return myoled_i2c_send(
        client,
        buffer,
        sizeof(buffer)
    );
}


static int myoled_send_cmds(
    struct i2c_client *client,
    const u8 *cmds,
    size_t len)
{
    u8 buffer[32];

    if (len == 0 || len > sizeof(buffer) - 1)
        return -EINVAL;

    buffer[0] = SSD1306_CONTROL_CMD;

    memcpy(&buffer[1], cmds, len);

    return myoled_i2c_send(
        client,
        buffer,
        len + 1
    );
}


static int myoled_set_power(
    struct myoled_dev *oled,
    bool enable)
{
    int ret;

    ret = myoled_send_cmd(
        oled->client,
        enable ? SSD1306_DISPLAY_ON
               : SSD1306_DISPLAY_OFF
    );

    if (!ret)
        oled->powered = enable;

    return ret;
}


static int myoled_send_data(
    struct i2c_client *client,
    const u8 *data,
    size_t len)
{
    u8 buffer[MYOLED_DATA_CHUNK + 1];

    if (len == 0 || len > MYOLED_DATA_CHUNK)
        return -EINVAL;

    buffer[0] = SSD1306_CONTROL_DATA;

    memcpy(&buffer[1], data, len);

    return myoled_i2c_send(
        client,
        buffer,
        len + 1
    );
}

static int myoled_set_address_window(
    struct i2c_client *client,
    u8 col_start,
    u8 col_end,
    u8 page_start,
    u8 page_end)
{
    u8 cmds[] = {
        SSD1306_SET_COLUMN_ADDR,
        col_start,
        col_end,

        SSD1306_SET_PAGE_ADDR,
        page_start,
        page_end
    };

    if (col_start > col_end ||
        col_end >= MYOLED_WIDTH ||
        page_start > page_end ||
        page_end >= MYOLED_PAGES)
        return -EINVAL;

    return myoled_send_cmds(
        client,
        cmds,
        sizeof(cmds)
    );
}


static int myoled_fb_flush(struct myoled_dev *oled)
{
    size_t offset;
    size_t chunk;
    int ret;

    ret = myoled_set_address_window(
        oled->client,
        0,
        oled->width - 1,
        0,
        (oled->height / 8) - 1
    );

    if (ret)
        return ret;

    for (offset = 0;
         offset < oled->fb_size;
         offset += chunk)
    {
        chunk = min_t(
            size_t,
            MYOLED_DATA_CHUNK,
            oled->fb_size - offset
        );

        ret = myoled_send_data(
            oled->client,
            &oled->framebuffer[offset],
            chunk
        );

        if (ret)
            return ret;
    }

    return 0;
}


static void myoled_fb_clear(
    struct myoled_dev *oled)
{
    memset(
        oled->framebuffer,
        0,
        oled->fb_size
    );
}




static int myoled_hw_init(struct i2c_client *client)
{
    int ret;

    static const u8 init_sequence[] = {

        SSD1306_DISPLAY_OFF,

        SSD1306_SET_CLOCK,       0x80,

        SSD1306_SET_MULTIPLEX,   0x3F,

        SSD1306_SET_OFFSET,      0x00,

        SSD1306_SET_START_LINE,

        SSD1306_SET_CHARGE_PUMP, 0x14,

        SSD1306_SET_MEMORY_MODE, 0x00,

        SSD1306_SEG_REMAP,

        SSD1306_COM_SCAN_DEC,

        SSD1306_SET_COM_PINS,    0x12,

        SSD1306_SET_CONTRAST,    0x7F,

        SSD1306_SET_PRECHARGE,   0xF1,

        SSD1306_SET_VCOMH,       0x20,

        SSD1306_SCROLL_OFF,

        SSD1306_DISPLAY_RAM,

        SSD1306_DISPLAY_NORMAL
    };

    ret = myoled_send_cmds(
        client,
        init_sequence,
        ARRAY_SIZE(init_sequence)
    );

    if (ret)
        return ret;

    dev_info(&client->dev,
             "SSD1306 initialized successfully\n");

    return 0;
}






static int myoled_probe(struct i2c_client *client)
{
    struct myoled_dev *oled;
    int ret;

    dev_info(&client->dev, "Probe called\n");

    if (!i2c_check_functionality(
            client->adapter, I2C_FUNC_I2C))
        return -EOPNOTSUPP;

    /* Allocate private device state */

    oled = kzalloc(sizeof(*oled), GFP_KERNEL);

    if (!oled)
        return -ENOMEM;

    oled->client = client;

    mutex_init(&oled->lock);

    kref_init(&oled->refcount);

    i2c_set_clientdata(client, oled);

    /* Read Device Tree properties */

    ret = myoled_parse_dt(oled);

    if (ret)
        goto free_device;

    /* Allocate framebuffer */

    ret = myoled_fb_init(oled);

    if (ret)
        goto free_device;

    /* Initialize hardware */

    ret = myoled_hw_init(client);

    if (ret)
        goto power_off;

    /* Clear the display */

    myoled_fb_clear(oled);

    ret = myoled_fb_flush(oled);

    if (ret)
        goto power_off;

    /* Enable display */

    ret = myoled_set_power(oled, true);

    if (ret)
        goto power_off;

    /* Register userspace interface */

    ret = myoled_register_chrdev(oled);

    if (ret)
        goto power_off;

    dev_info(&client->dev,
             "OLED ready: /dev/myoled\n");

    return 0;

power_off:
    myoled_set_power(oled, false);

free_device:
    i2c_set_clientdata(client, NULL);

    kref_put(
        &oled->refcount,
        myoled_free
    );

    return ret;
}




static void myoled_remove(struct i2c_client *client)
{
    struct myoled_dev *oled;
    int ret;

    oled = i2c_get_clientdata(client);

    /* Prevent new userspace opens */

    myoled_unregister_chrdev(oled);

    /* Prevent further hardware access */

    mutex_lock(&oled->lock);

    oled->disconnected = true;

    ret = myoled_set_power(oled, false);

    if (ret)
        dev_warn(&client->dev,
                 "Failed to power off: %d\n",
                 ret);

    oled->client = NULL;

    mutex_unlock(&oled->lock);

    i2c_set_clientdata(client, NULL);

    /* Release the driver's reference */

    kref_put(
        &oled->refcount,
        myoled_free
    );

    dev_info(&client->dev,
             "OLED device removed\n");
}


static struct i2c_driver myoled_driver = {
    .driver = {
        .name = "myoled",
        .of_match_table = myoled_of_match,
    },

    .probe = myoled_probe,
    .remove = myoled_remove,
};

static int __init myoled_init(void)
{
    pr_info("myoled: Registering I2C driver\n");

    return i2c_add_driver(&myoled_driver);
}

static void __exit myoled_exit(void)
{
    i2c_del_driver(&myoled_driver);

    pr_info("myoled: I2C driver unregistered\n");
}


module_init(myoled_init);
module_exit(myoled_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Custom SSD1306 OLED Driver");
MODULE_AUTHOR("Iliya Sarami");
MODULE_VERSION("0.2.0");
