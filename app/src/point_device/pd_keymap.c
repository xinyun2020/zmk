/*
 * Copyright (c) 2020 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 *
 * Point-device keymap: slider/trackball binding tables + pd_raw_event dispatch.
 * Ported from the ptdevice-refactor keymap.c so the fork's keymap.c stays
 * stock; self-gates on the zmk,keymap-sliders / zmk,keymap-trackballs nodes.
 */

#define DT_DRV_COMPAT zmk_keymap

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <drivers/behavior.h>

#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/behavior.h>
#include <zmk/keymap.h>
#include <zmk/sliders.h>
#include <zmk/trackballs.h>
#include <zmk/event_manager.h>
#include <zmk/events/pd_raw_event.h>

#if ZMK_KEYMAP_HAS_SLIDERS

#define _TRANSFORM_SLIDER_ENTRY(idx, layer)                                                        \
    {                                                                                              \
        .behavior_dev = DEVICE_DT_NAME(DT_PHANDLE_BY_IDX(layer, slider_bindings, idx)),            \
        .param1 = COND_CODE_0(DT_PHA_HAS_CELL_AT_IDX(layer, slider_bindings, idx, param1), (0),    \
                              (DT_PHA_BY_IDX(layer, slider_bindings, idx, param1))),               \
        .param2 = COND_CODE_0(DT_PHA_HAS_CELL_AT_IDX(layer, slider_bindings, idx, param2), (0),    \
                              (DT_PHA_BY_IDX(layer, slider_bindings, idx, param2))),               \
    }

#define SLIDER_LAYER(node)                                                                         \
    COND_CODE_1(                                                                                   \
        DT_NODE_HAS_PROP(node, slider_bindings),                                                   \
        ({LISTIFY(DT_PROP_LEN(node, slider_bindings), _TRANSFORM_SLIDER_ENTRY, (, ), node)}),       \
        ({}))

static struct zmk_behavior_binding zmk_slider_keymap[ZMK_KEYMAP_LAYERS_LEN]
                                                    [ZMK_KEYMAP_SLIDERS_LEN] = {
                                                        DT_INST_FOREACH_CHILD_SEP(0, SLIDER_LAYER, (, ))};

#endif /* ZMK_KEYMAP_HAS_SLIDERS */

#if ZMK_KEYMAP_HAS_TRACKBALLS

#define _TRANSFORM_TRACKBALL_ENTRY(idx, layer)                                                     \
    {                                                                                              \
        .behavior_dev = DEVICE_DT_NAME(DT_PHANDLE_BY_IDX(layer, trackball_bindings, idx)),         \
        .param1 = COND_CODE_0(DT_PHA_HAS_CELL_AT_IDX(layer, trackball_bindings, idx, param1), (0), \
                              (DT_PHA_BY_IDX(layer, trackball_bindings, idx, param1))),            \
        .param2 = COND_CODE_0(DT_PHA_HAS_CELL_AT_IDX(layer, trackball_bindings, idx, param2), (0), \
                              (DT_PHA_BY_IDX(layer, trackball_bindings, idx, param2))),            \
        .param3 = COND_CODE_0(DT_PHA_HAS_CELL_AT_IDX(layer, trackball_bindings, idx, param3), (0), \
                              (DT_PHA_BY_IDX(layer, trackball_bindings, idx, param3))),            \
        .param4 = COND_CODE_0(DT_PHA_HAS_CELL_AT_IDX(layer, trackball_bindings, idx, param4), (0), \
                              (DT_PHA_BY_IDX(layer, trackball_bindings, idx, param4))),            \
    }

#define TRACKBALL_LAYER(node)                                                                      \
    COND_CODE_1(                                                                                   \
        DT_NODE_HAS_PROP(node, trackball_bindings),                                                \
        ({LISTIFY(DT_PROP_LEN(node, trackball_bindings), _TRANSFORM_TRACKBALL_ENTRY, (, ), node)}), \
        ({}))

static struct zmk_behavior_binding zmk_trackball_keymap[ZMK_KEYMAP_LAYERS_LEN]
                                                       [ZMK_KEYMAP_TRACKBALLS_LEN] = {
                                                        DT_INST_FOREACH_CHILD_SEP(0, TRACKBALL_LAYER, (, ))};

#endif /* ZMK_KEYMAP_HAS_TRACKBALLS */

#if ZMK_KEYMAP_HAS_SLIDERS
inline static int zmk_keymap_slider_triggered(uint8_t id, int16_t dx, int16_t dy, int dt,
                                              int64_t timestamp) {
    for (int layer = ZMK_KEYMAP_LAYERS_LEN - 1; layer >= zmk_keymap_layer_default(); layer--) {
        if (zmk_keymap_layer_active(layer) && zmk_slider_keymap[layer] != NULL) {
            struct zmk_behavior_binding *binding = &zmk_slider_keymap[layer][id];
            const struct device *behavior;
            int ret;

            LOG_INF("layer: %d slider_id: %d, binding name: %s", layer, id,
                    binding->behavior_dev);

            behavior = zmk_behavior_get_binding(binding->behavior_dev);

            if (!behavior) {
                LOG_DBG("No behavior assigned to %d on layer %d", id, layer);
                continue;
            }

            ret = behavior_pd_keymap_binding_triggered(binding, dx, dy, dt, timestamp);

            if (ret > 0) {
                LOG_DBG("behavior processing to continue to next layer");
                continue;
            } else if (ret < 0) {
                LOG_DBG("Behavior returned error: %d", ret);
                return ret;
            } else {
                return ret;
            }
        }
    }

    return -ENOTSUP;
}
#endif /* ZMK_KEYMAP_HAS_SLIDERS */

#if ZMK_KEYMAP_HAS_TRACKBALLS
inline static int zmk_keymap_trackball_triggered(uint8_t id, int16_t dx, int16_t dy, int dt,
                                                 int64_t timestamp) {
    for (int layer = ZMK_KEYMAP_LAYERS_LEN - 1; layer >= zmk_keymap_layer_default(); layer--) {
        if (zmk_keymap_layer_active(layer) && zmk_trackball_keymap[layer] != NULL) {
            struct zmk_behavior_binding *binding = &zmk_trackball_keymap[layer][id];
            const struct device *behavior;
            int ret;

            LOG_INF("layer: %d trackball_id: %d, binding name: %s", layer, id,
                    binding->behavior_dev);

            behavior = zmk_behavior_get_binding(binding->behavior_dev);

            if (!behavior) {
                LOG_DBG("No behavior assigned to %d on layer %d", id, layer);
                continue;
            }

            ret = behavior_pd_keymap_binding_triggered(binding, dx, dy, dt, timestamp);

            if (ret > 0) {
                LOG_DBG("behavior processing to continue to next layer");
                continue;
            } else if (ret < 0) {
                LOG_DBG("Behavior returned error: %d", ret);
                return ret;
            } else {
                return ret;
            }
        }
    }

    return -ENOTSUP;
}
#endif /* ZMK_KEYMAP_HAS_TRACKBALLS */

#if ZMK_KEYMAP_HAS_SLIDERS || ZMK_KEYMAP_HAS_TRACKBALLS
static int pd_keymap_listener(const zmk_event_t *eh) {
    const struct zmk_pd_raw_event *pd_ev = as_zmk_pd_raw_event(eh);
    if (pd_ev == NULL) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    switch (pd_ev->type) {
#if ZMK_KEYMAP_HAS_SLIDERS
    case SLIDER:
        return zmk_keymap_slider_triggered(pd_ev->id, pd_ev->dx, pd_ev->dy, pd_ev->dt,
                                           pd_ev->update_time);
#endif
#if ZMK_KEYMAP_HAS_TRACKBALLS
    case TRACKBALL:
        return zmk_keymap_trackball_triggered(pd_ev->id, pd_ev->dx, pd_ev->dy, pd_ev->dt,
                                              pd_ev->update_time);
#endif
    default:
        return ZMK_EV_EVENT_BUBBLE;
    }
}

ZMK_LISTENER(pd_keymap, pd_keymap_listener);
ZMK_SUBSCRIPTION(pd_keymap, zmk_pd_raw_event);

#endif /* SLIDERS || TRACKBALLS */
