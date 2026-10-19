/*
 * Copyright 2026 Google LLC
 * SPDX-License-Identifier: MIT
 */

#ifndef DRI_MINIGBM_INTERFACE_H
#define DRI_MINIGBM_INTERFACE_H

#include <stdbool.h>
#include <stdint.h>

#ifndef MESA_INTERFACE_H
#include <GL/internal/dri_interface.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Downstream ChromiumOS dispatch table between minigbm (dri.c) and Mesa's
 * libgallium_dri.so.
 *
 * Entrypoint signatures and parameters mirror the legacy __DRIcoreExtension,
 * __DRIdri2Extension, __DRIimageExtension, and __DRI2flushExtension methods
 * consumed by minigbm. Image allocation entrypoints accept the fixed
 * DRI_MINIGBM_FORMAT_* (__DRI_IMAGE_FORMAT_*) tokens below so Gallium's
 * internal enum pipe_format remains private to Mesa.
 *
 * Versioning and ABI rules:
 * - DRI_MINIGBM_GET_INTERFACE_SYMBOL, the 2-argument C prototype of
 *   dri_minigbm_get_interface(), and the 8-byte { abi_version,
 *   mesa_version } prefix at offset 0 of struct dri_minigbm_interface are
 *   permanently frozen across all versions so runtime skew fails cleanly
 *   without dlsym() signature undefined behavior.
 * - Any callback-signature, struct-layout, format-token, or semantic change
 *   MUST increment DRI_MINIGBM_INTERFACE_VERSION and update minigbm's
 *   MINIGBM_DRI_INTERFACE_VERSION in lockstep.
 * - dri_minigbm_get_interface() validates requested_mesa_version against
 *   Mesa's top-level VERSION at runtime so any Mesa uprev requires an
 *   explicit update to minigbm's MINIGBM_DRI_MESA_VERSION.
 */
#define DRI_MINIGBM_INTERFACE_VERSION 1u
#define DRI_MINIGBM_GET_INTERFACE_SYMBOL "dri_minigbm_get_interface"

#define DRI_MINIGBM_MESA_VERSION_ENCODE(major, minor, patch) \
   ((((major) & 0xffffu) << 16) | (((minor) & 0xffu) << 8) | \
    ((patch) & 0xffu))
#define DRI_MINIGBM_MESA_VERSION_MAJOR(ver) (((ver) >> 16) & 0xffffu)
#define DRI_MINIGBM_MESA_VERSION_MINOR(ver) (((ver) >> 8) & 0xffu)
#define DRI_MINIGBM_MESA_VERSION_PATCH(ver) ((ver) & 0xffu)

#define DRI_MINIGBM_FORMAT_RGB565        0x1001
#define DRI_MINIGBM_FORMAT_XRGB8888      0x1002
#define DRI_MINIGBM_FORMAT_ARGB8888      0x1003
#define DRI_MINIGBM_FORMAT_ABGR8888      0x1004
#define DRI_MINIGBM_FORMAT_XBGR8888      0x1005
#define DRI_MINIGBM_FORMAT_R8            0x1006
#define DRI_MINIGBM_FORMAT_GR88          0x1007
#define DRI_MINIGBM_FORMAT_XRGB2101010   0x1009
#define DRI_MINIGBM_FORMAT_ARGB2101010   0x100a
#define DRI_MINIGBM_FORMAT_XBGR2101010   0x1010
#define DRI_MINIGBM_FORMAT_ABGR2101010   0x1011
#define DRI_MINIGBM_FORMAT_ABGR16161616F 0x1015

#ifndef MESA_INTERFACE_H
#define __DRI_IMAGE_FORMAT_RGB565        DRI_MINIGBM_FORMAT_RGB565
#define __DRI_IMAGE_FORMAT_XRGB8888      DRI_MINIGBM_FORMAT_XRGB8888
#define __DRI_IMAGE_FORMAT_ARGB8888      DRI_MINIGBM_FORMAT_ARGB8888
#define __DRI_IMAGE_FORMAT_ABGR8888      DRI_MINIGBM_FORMAT_ABGR8888
#define __DRI_IMAGE_FORMAT_XBGR8888      DRI_MINIGBM_FORMAT_XBGR8888
#define __DRI_IMAGE_FORMAT_R8            DRI_MINIGBM_FORMAT_R8
#define __DRI_IMAGE_FORMAT_GR88          DRI_MINIGBM_FORMAT_GR88
#define __DRI_IMAGE_FORMAT_XRGB2101010   DRI_MINIGBM_FORMAT_XRGB2101010
#define __DRI_IMAGE_FORMAT_ARGB2101010   DRI_MINIGBM_FORMAT_ARGB2101010
#define __DRI_IMAGE_FORMAT_XBGR2101010   DRI_MINIGBM_FORMAT_XBGR2101010
#define __DRI_IMAGE_FORMAT_ABGR2101010   DRI_MINIGBM_FORMAT_ABGR2101010
#define __DRI_IMAGE_FORMAT_ABGR16161616F DRI_MINIGBM_FORMAT_ABGR16161616F
#endif

struct __DRIscreenRec;
struct __DRIcontextRec;
struct __DRIdrawableRec;
struct __DRIconfigRec;
struct __DRIimageRec;

struct dri_minigbm_interface {
   /* Frozen 8-byte header at offset 0 across all interface versions. */
   uint32_t abi_version;
   uint32_t mesa_version;

   /*
    * extensions and driver_extensions are unused and ignored.
    * When driver_configs is non-NULL, *driver_configs is set to Mesa-owned
    * static storage (an empty NULL-terminated array) and must not be freed
    * by the caller.
    */
   struct __DRIscreenRec *(*create_new_screen2)(
      int screen, int fd, const __DRIextension **extensions,
      const __DRIextension **driver_extensions,
      const struct __DRIconfigRec ***driver_configs, void *loader_private);
   void (*destroy_screen)(struct __DRIscreenRec *screen);

   struct __DRIcontextRec *(*create_new_context)(
      struct __DRIscreenRec *screen, const struct __DRIconfigRec *config,
      struct __DRIcontextRec *shared, void *loader_private);
   void (*destroy_context)(struct __DRIcontextRec *context);
   void (*flush_with_flags)(
      struct __DRIcontextRec *ctx, struct __DRIdrawableRec *drawable,
      unsigned flags, enum __DRI2throttleReason throttle_reason);

   struct __DRIimageRec *(*create_image)(
      struct __DRIscreenRec *screen, int width, int height, int format,
      unsigned int use, void *loader_private);
   struct __DRIimageRec *(*create_image_with_modifiers)(
      struct __DRIscreenRec *screen, int width, int height, int format,
      const uint64_t *modifiers, const unsigned int modifier_count,
      void *loader_private);
   struct __DRIimageRec *(*create_image_from_fds)(
      struct __DRIscreenRec *screen, int width, int height, int fourcc,
      int *fds, int num_fds, int *strides, int *offsets,
      void *loader_private);
   struct __DRIimageRec *(*create_image_from_dma_bufs2)(
      struct __DRIscreenRec *screen, int width, int height, int fourcc,
      uint64_t modifier, int *fds, int num_fds, int *strides, int *offsets,
      enum __DRIYUVColorSpace color_space, enum __DRISampleRange sample_range,
      enum __DRIChromaSiting horiz_siting, enum __DRIChromaSiting vert_siting,
      unsigned *error, void *loader_private);
   struct __DRIimageRec *(*from_planar)(
      struct __DRIimageRec *image, int plane, void *loader_private);
   void (*destroy_image)(struct __DRIimageRec *image);

   unsigned char (*query_image)(
      struct __DRIimageRec *image, int attrib, int *value);
   void *(*map_image)(
      struct __DRIcontextRec *context, struct __DRIimageRec *image,
      int x0, int y0, int width, int height, unsigned int flags,
      int *stride, void **data);
   void (*unmap_image)(
      struct __DRIcontextRec *context, struct __DRIimageRec *image,
      void *data);

   bool (*query_dma_buf_modifiers)(
      struct __DRIscreenRec *screen, int fourcc, int max, uint64_t *modifiers,
      unsigned int *external_only, int *count);
   bool (*query_dma_buf_format_modifier_attribs)(
      struct __DRIscreenRec *screen, uint32_t fourcc, uint64_t modifier,
      int attrib, uint64_t *value);
};

typedef const struct dri_minigbm_interface *(
   *dri_minigbm_get_interface_fn)(uint32_t requested_abi_version,
                                  uint32_t requested_mesa_version);

const struct dri_minigbm_interface *
dri_minigbm_get_interface(uint32_t requested_abi_version,
                          uint32_t requested_mesa_version);

#ifdef __cplusplus
}
#endif

#endif /* DRI_MINIGBM_INTERFACE_H */
