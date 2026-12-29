/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Wrapper for the Android 4.4 heatqlte sensors HAL.
 *
 * That HAL is a version 0 device. It ends after poll(), so it has no batch()
 * or flush(), and it does not stamp events with the clock Android 9 expects.
 */

#define LOG_TAG "sensors_heatqlte"

#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <hardware/hardware.h>
#include <hardware/sensors.h>
#include <log/log.h>

#define MAX_SENSORS 8

struct wrapper_device {
    struct sensors_poll_device_1 base;
    struct sensors_poll_device_t *vendor;
    pthread_mutex_t lock;
    int enabled[MAX_SENSORS];
    int flushes[MAX_SENSORS];
};

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static struct sensors_module_t *g_vendor;
static struct sensor_t g_sensors[MAX_SENSORS];
static int g_count;

static int load_vendor(void)
{
    struct sensor_t const *list = NULL;
    int i, count, ret = 0;

    pthread_mutex_lock(&g_lock);
    if (g_vendor)
        goto out;

    ret = hw_get_module_by_class(SENSORS_HARDWARE_MODULE_ID, "vendor",
            (const struct hw_module_t **)&g_vendor);
    if (ret) {
        ALOGE("failed to open the vendor sensors module: %s", strerror(-ret));
        g_vendor = NULL;
        goto out;
    }

    count = g_vendor->get_sensors_list(g_vendor, &list);
    if (count > MAX_SENSORS)
        count = MAX_SENSORS;
    for (i = 0; i < count; i++) {
        g_sensors[i] = list[i];
        /* These fields were reserved in Android 4.4 */
        g_sensors[i].stringType = NULL;
        g_sensors[i].requiredPermission = NULL;
        g_sensors[i].fifoReservedEventCount = 0;
        g_sensors[i].fifoMaxEventCount = 0;
        g_sensors[i].maxDelay = 0;
        g_sensors[i].flags = SENSOR_FLAG_CONTINUOUS_MODE;
        if (g_sensors[i].type == SENSOR_TYPE_ACCELEROMETER)
            g_sensors[i].stringType = SENSOR_STRING_TYPE_ACCELEROMETER;
    }
    g_count = count > 0 ? count : 0;
out:
    pthread_mutex_unlock(&g_lock);
    return ret;
}

static int find_sensor(int handle)
{
    int i;

    for (i = 0; i < g_count; i++)
        if (g_sensors[i].handle == handle)
            return i;
    return -1;
}

static int64_t boottime_ns(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_BOOTTIME, &ts);
    return (int64_t)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

static int wrapper_activate(struct sensors_poll_device_t *dev, int handle, int enabled)
{
    struct wrapper_device *w = (struct wrapper_device *)dev;
    int i = find_sensor(handle);
    int ret;

    if (i < 0)
        return -EINVAL;

    ret = w->vendor->activate(w->vendor, handle, enabled);
    if (ret >= 0) {
        pthread_mutex_lock(&w->lock);
        w->enabled[i] = enabled;
        if (!enabled)
            w->flushes[i] = 0;
        pthread_mutex_unlock(&w->lock);
        ret = 0;
    }
    return ret;
}

static int wrapper_set_delay(struct sensors_poll_device_t *dev, int handle, int64_t ns)
{
    struct wrapper_device *w = (struct wrapper_device *)dev;
    int ret;

    if (find_sensor(handle) < 0)
        return -EINVAL;

    ret = w->vendor->setDelay(w->vendor, handle, ns);
    return ret < 0 ? ret : 0;
}

static int wrapper_batch(struct sensors_poll_device_1 *dev, int handle, int flags,
        int64_t period_ns, int64_t timeout __attribute__((unused)))
{
    (void)flags;
    return wrapper_set_delay((struct sensors_poll_device_t *)dev, handle, period_ns);
}

/*
 * There is no FIFO, so a flush completes with the next batch of events.
 * Events keep coming while the sensor is enabled, which wakes poll().
 */
static int wrapper_flush(struct sensors_poll_device_1 *dev, int handle)
{
    struct wrapper_device *w = (struct wrapper_device *)dev;
    int i = find_sensor(handle);
    int ret = 0;

    if (i < 0)
        return -EINVAL;

    pthread_mutex_lock(&w->lock);
    if (w->enabled[i])
        w->flushes[i]++;
    else
        ret = -EINVAL;
    pthread_mutex_unlock(&w->lock);
    return ret;
}

static int take_flushes(struct wrapper_device *w, sensors_event_t *data, int count)
{
    int i, n = 0;

    pthread_mutex_lock(&w->lock);
    for (i = 0; i < g_count; i++) {
        while (w->flushes[i] > 0 && n < count) {
            memset(&data[n], 0, sizeof(data[n]));
            data[n].version = META_DATA_VERSION;
            data[n].type = SENSOR_TYPE_META_DATA;
            data[n].meta_data.what = META_DATA_FLUSH_COMPLETE;
            data[n].meta_data.sensor = g_sensors[i].handle;
            w->flushes[i]--;
            n++;
        }
    }
    pthread_mutex_unlock(&w->lock);
    return n;
}

static int wrapper_poll(struct sensors_poll_device_t *dev, sensors_event_t *data, int count)
{
    struct wrapper_device *w = (struct wrapper_device *)dev;
    int64_t now;
    int i, n;

    n = take_flushes(w, data, count);
    if (n > 0)
        return n;

    n = w->vendor->poll(w->vendor, data, count);
    if (n > 0) {
        now = boottime_ns();
        for (i = 0; i < n; i++) {
            data[i].timestamp = now;
            data[i].flags = 0;
        }
    }
    return n;
}

static int wrapper_close(struct hw_device_t *dev)
{
    struct wrapper_device *w = (struct wrapper_device *)dev;
    int ret;

    if (!w)
        return -EINVAL;

    ret = w->vendor->common.close(&w->vendor->common);
    pthread_mutex_destroy(&w->lock);
    free(w);
    return ret;
}

static int wrapper_open(const struct hw_module_t *module, const char *id,
        struct hw_device_t **device)
{
    struct wrapper_device *w;
    int ret;

    *device = NULL;

    ret = load_vendor();
    if (ret)
        return ret;

    w = calloc(1, sizeof(*w));
    if (!w)
        return -ENOMEM;

    ret = g_vendor->common.methods->open(&g_vendor->common, id,
            (struct hw_device_t **)&w->vendor);
    if (ret) {
        ALOGE("failed to open the vendor sensors device: %s", strerror(-ret));
        free(w);
        return ret;
    }

    pthread_mutex_init(&w->lock, NULL);
    w->base.common.tag = HARDWARE_DEVICE_TAG;
    w->base.common.version = SENSORS_DEVICE_API_VERSION_1_3;
    w->base.common.module = (struct hw_module_t *)module;
    w->base.common.close = wrapper_close;
    w->base.activate = wrapper_activate;
    w->base.setDelay = wrapper_set_delay;
    w->base.poll = wrapper_poll;
    w->base.batch = wrapper_batch;
    w->base.flush = wrapper_flush;

    *device = &w->base.common;
    return 0;
}

static int wrapper_get_sensors_list(struct sensors_module_t *module,
        struct sensor_t const **list)
{
    (void)module;
    *list = g_sensors;
    return load_vendor() ? 0 : g_count;
}

static struct hw_module_methods_t wrapper_methods = {
    .open = wrapper_open,
};

struct sensors_module_t HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .version_major = 1,
        .version_minor = 0,
        .id = SENSORS_HARDWARE_MODULE_ID,
        .name = "heatqlte sensors wrapper",
        .author = "The LineageOS Project",
        .methods = &wrapper_methods,
    },
    .get_sensors_list = wrapper_get_sensors_list,
};
