/*
 * Copyright 2026 Google LLC
 * SPDX-License-Identifier: MIT
 */

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "drm-uapi/drm_fourcc.h"
#include "dri_helpers.h"
#include "dri_screen.h"
#include "dri_util.h"
#include "loader_dri_helper.h"
#include "pipe-loader/pipe_loader.h"
#include "util/macros.h"

/* Must follow dri_util.h so MESA_INTERFACE_H suppresses dri_interface.h. */
#include "GL/internal/dri_minigbm_interface.h"

#if DRI_MINIGBM_INTERFACE_VERSION != 1u
#error "Update dri_minigbm_vtable for new DRI_MINIGBM_INTERFACE_VERSION"
#endif

#define DRI_MINIGBM_MESA_VERSION \
   DRI_MINIGBM_MESA_VERSION_ENCODE(MESA_VERSION_MAJOR, \
                                   MESA_VERSION_MINOR, \
                                   MESA_VERSION_PATCH)

static const struct __DRIconfigRec *empty_driver_configs[] = { NULL };

static enum pipe_format
dri_minigbm_format_to_pipe_format(int format)
{
   switch (format) {
   case DRI_MINIGBM_FORMAT_RGB565:
      return __DRI_IMAGE_FORMAT_RGB565;
   case DRI_MINIGBM_FORMAT_XRGB8888:
      return __DRI_IMAGE_FORMAT_XRGB8888;
   case DRI_MINIGBM_FORMAT_ARGB8888:
      return __DRI_IMAGE_FORMAT_ARGB8888;
   case DRI_MINIGBM_FORMAT_ABGR8888:
      return __DRI_IMAGE_FORMAT_ABGR8888;
   case DRI_MINIGBM_FORMAT_XBGR8888:
      return __DRI_IMAGE_FORMAT_XBGR8888;
   case DRI_MINIGBM_FORMAT_R8:
      return __DRI_IMAGE_FORMAT_R8;
   case DRI_MINIGBM_FORMAT_GR88:
      return __DRI_IMAGE_FORMAT_GR88;
   case DRI_MINIGBM_FORMAT_XRGB2101010:
      return __DRI_IMAGE_FORMAT_XRGB2101010;
   case DRI_MINIGBM_FORMAT_ARGB2101010:
      return __DRI_IMAGE_FORMAT_ARGB2101010;
   case DRI_MINIGBM_FORMAT_XBGR2101010:
      return __DRI_IMAGE_FORMAT_XBGR2101010;
   case DRI_MINIGBM_FORMAT_ABGR2101010:
      return __DRI_IMAGE_FORMAT_ABGR2101010;
   case DRI_MINIGBM_FORMAT_ABGR16161616F:
      return __DRI_IMAGE_FORMAT_ABGR16161616F;
   default:
      return PIPE_FORMAT_NONE;
   }
}

static struct __DRIscreenRec *
dri_minigbm_create_new_screen2(int scrn, int fd,
                               const __DRIextension **loader_extensions,
                               const __DRIextension **driver_extensions,
                               const struct __DRIconfigRec ***driver_configs,
                               void *loader_private)
{
   static const __DRIextension *empty_extensions[] = { NULL };
   const struct dri_config **configs = NULL;
   struct dri_screen *screen;

   (void)loader_extensions;
   (void)driver_extensions;

   if (fd < 0) {
      errno = EINVAL;
      return NULL;
   }

   errno = 0;
   screen = driCreateNewScreen3(scrn, fd, empty_extensions, DRI_SCREEN_DRI3,
                                &configs, false, false, loader_private);
   if (configs) {
      for (unsigned i = 0; configs[i]; i++)
         free((struct dri_config *)configs[i]);
      free(configs);
   }
   if (!screen) {
      if (errno == 0)
         errno = ENODEV;
      return NULL;
   }

   if (!screen->dev || !screen->dev->driver_name ||
       strcmp(screen->dev->driver_name, "radeonsi") != 0) {
      driDestroyScreen(screen);
      errno = ENODEV;
      return NULL;
   }

   if (driver_configs)
      *driver_configs = empty_driver_configs;

   return (struct __DRIscreenRec *)screen;
}

static void
dri_minigbm_destroy_screen(struct __DRIscreenRec *screen)
{
   driDestroyScreen((struct dri_screen *)screen);
}

static struct __DRIcontextRec *
dri_minigbm_create_new_context(struct __DRIscreenRec *screen,
                               const struct __DRIconfigRec *config,
                               struct __DRIcontextRec *shared,
                               void *loader_private)
{
   if (!screen)
      return NULL;

   return (struct __DRIcontextRec *)driCreateNewContext(
      (struct dri_screen *)screen, (const struct dri_config *)config,
      (struct dri_context *)shared, loader_private, false);
}

static void
dri_minigbm_destroy_context(struct __DRIcontextRec *context)
{
   driDestroyContext((struct dri_context *)context);
}

static void
dri_minigbm_flush_with_flags(struct __DRIcontextRec *ctx,
                             struct __DRIdrawableRec *drawable,
                             unsigned flags,
                             enum __DRI2throttleReason throttle_reason)
{
   if (ctx) {
      dri_flush((struct dri_context *)ctx, (struct dri_drawable *)drawable,
                flags, throttle_reason);
   }
}

static struct __DRIimageRec *
dri_minigbm_alloc_image(struct __DRIscreenRec *screen,
                        int width, int height, int format,
                        unsigned int use,
                        const uint64_t *modifiers,
                        unsigned int modifier_count,
                        void *loader_private)
{
   enum pipe_format pipe_fmt = dri_minigbm_format_to_pipe_format(format);
   struct dri_image *img;

   if (!screen || width <= 0 || height <= 0 ||
       pipe_fmt == PIPE_FORMAT_NONE ||
       (modifiers == NULL) != (modifier_count == 0)) {
      errno = EINVAL;
      return NULL;
   }

   errno = 0;
   img = dri_create_image_with_modifiers((struct dri_screen *)screen,
                                         (uint32_t)width, (uint32_t)height,
                                         (uint32_t)pipe_fmt, use,
                                         modifiers, modifier_count,
                                         loader_private);
   if (!img && errno == 0)
      errno = EINVAL;

   return (struct __DRIimageRec *)img;
}

static struct __DRIimageRec *
dri_minigbm_create_image(struct __DRIscreenRec *screen,
                         int width, int height, int format,
                         unsigned int use, void *loader_private)
{
   return dri_minigbm_alloc_image(screen, width, height, format, use,
                                  NULL, 0, loader_private);
}

static struct __DRIimageRec *
dri_minigbm_create_image_with_modifiers(struct __DRIscreenRec *screen,
                                        int width, int height, int format,
                                        const uint64_t *modifiers,
                                        const unsigned int modifier_count,
                                        void *loader_private)
{
   return dri_minigbm_alloc_image(screen, width, height, format,
                                  __DRI_IMAGE_USE_SHARE,
                                  modifiers, modifier_count, loader_private);
}

static struct __DRIimageRec *
dri_minigbm_create_image_from_dma_bufs2(
   struct __DRIscreenRec *screen,
   int width, int height, int fourcc,
   uint64_t modifier, int *fds, int num_fds,
   int *strides, int *offsets,
   enum __DRIYUVColorSpace color_space,
   enum __DRISampleRange sample_range,
   enum __DRIChromaSiting horiz_siting,
   enum __DRIChromaSiting vert_siting,
   unsigned *error, void *loader_private)
{
   unsigned local_error = __DRI_IMAGE_ERROR_SUCCESS;
   struct dri_image *img;

   if (!screen || width <= 0 || height <= 0 || !fds || !strides || !offsets) {
      if (error)
         *error = __DRI_IMAGE_ERROR_BAD_PARAMETER;
      errno = EINVAL;
      return NULL;
   }

   errno = 0;
   img = dri2_from_dma_bufs((struct dri_screen *)screen, width, height,
                            fourcc, modifier, fds, num_fds, strides, offsets,
                            color_space, sample_range, horiz_siting,
                            vert_siting, 0, &local_error, loader_private);
   if (error)
      *error = local_error;
   if (!img && errno == 0)
      errno = (local_error == __DRI_IMAGE_ERROR_BAD_ALLOC) ? ENOMEM : EINVAL;

   return (struct __DRIimageRec *)img;
}

static struct __DRIimageRec *
dri_minigbm_create_image_from_fds(struct __DRIscreenRec *screen,
                                  int width, int height, int fourcc,
                                  int *fds, int num_fds,
                                  int *strides, int *offsets,
                                  void *loader_private)
{
   return dri_minigbm_create_image_from_dma_bufs2(
      screen, width, height, fourcc, DRM_FORMAT_MOD_INVALID,
      fds, num_fds, strides, offsets,
      __DRI_YUV_COLOR_SPACE_UNDEFINED,
      __DRI_YUV_RANGE_UNDEFINED,
      __DRI_YUV_CHROMA_SITING_UNDEFINED,
      __DRI_YUV_CHROMA_SITING_UNDEFINED,
      NULL, loader_private);
}

static struct __DRIimageRec *
dri_minigbm_from_planar(struct __DRIimageRec *image, int plane,
                        void *loader_private)
{
   if (!image)
      return NULL;
   return (struct __DRIimageRec *)dri2_from_planar(
      (struct dri_image *)image, plane, loader_private);
}

static void
dri_minigbm_destroy_image(struct __DRIimageRec *image)
{
   if (image)
      dri2_destroy_image((struct dri_image *)image);
}

static unsigned char
dri_minigbm_query_image(struct __DRIimageRec *image, int attrib, int *value)
{
   unsigned char ok;

   if (!image || !value) {
      errno = EINVAL;
      return 0;
   }

   errno = 0;
   ok = dri2_query_image((struct dri_image *)image, attrib, value);
   if (!ok && errno == 0)
      errno = EINVAL;

   return ok;
}

static void *
dri_minigbm_map_image(struct __DRIcontextRec *context,
                      struct __DRIimageRec *image,
                      int x0, int y0, int width, int height,
                      unsigned int flags, int *stride, void **data)
{
   const struct dri2_format_mapping *map;
   struct dri_image *dri_img;
   struct pipe_resource *res;
   void *addr;

   if (!context || !image || !stride || !data || *data ||
       x0 < 0 || y0 < 0 || width <= 0 || height <= 0 ||
       !(flags & __DRI_IMAGE_TRANSFER_READ_WRITE) ||
       (flags & ~__DRI_IMAGE_TRANSFER_READ_WRITE)) {
      errno = EINVAL;
      return NULL;
   }

   dri_img = (struct dri_image *)image;
   map = dri2_get_mapping_by_format(dri_img->dri_format);
   if (!map || map->nplanes <= 0 ||
       dri_img->plane >= (unsigned)map->nplanes) {
      errno = EINVAL;
      return NULL;
   }

   res = dri_img->texture;
   for (unsigned p = 0; res && p < dri_img->plane; p++)
      res = res->next;
   if (!res ||
       (uint64_t)x0 + (uint64_t)width > res->width0 ||
       (uint64_t)y0 + (uint64_t)height > res->height0) {
      errno = EINVAL;
      return NULL;
   }

   errno = 0;
   addr = dri2_map_image((struct dri_context *)context, dri_img,
                         x0, y0, width, height, flags, stride, data);
   if (!addr && errno == 0)
      errno = EINVAL;

   return addr;
}

static void
dri_minigbm_unmap_image(struct __DRIcontextRec *context,
                        struct __DRIimageRec *image, void *data)
{
   if (context && image && data) {
      dri2_unmap_image((struct dri_context *)context,
                       (struct dri_image *)image, data);
   }
}

static bool
dri_minigbm_query_dma_buf_modifiers(struct __DRIscreenRec *screen,
                                    int fourcc, int max,
                                    uint64_t *modifiers,
                                    unsigned int *external_only, int *count)
{
   if (!screen || !count || max < 0 || (max > 0 && !modifiers))
      return false;

   return dri_query_dma_buf_modifiers((struct dri_screen *)screen, fourcc,
                                      max, max > 0 ? modifiers : NULL,
                                      max > 0 ? external_only : NULL, count);
}

static bool
dri_minigbm_query_dma_buf_format_modifier_attribs(
   struct __DRIscreenRec *screen,
   uint32_t fourcc, uint64_t modifier, int attrib, uint64_t *value)
{
   if (!screen || !value)
      return false;

   return dri2_query_dma_buf_format_modifier_attribs(
      (struct dri_screen *)screen, fourcc, modifier, attrib, value);
}

static const struct dri_minigbm_interface dri_minigbm_vtable = {
   .abi_version = DRI_MINIGBM_INTERFACE_VERSION,
   .mesa_version = DRI_MINIGBM_MESA_VERSION,
   .create_new_screen2 = dri_minigbm_create_new_screen2,
   .destroy_screen = dri_minigbm_destroy_screen,
   .create_new_context = dri_minigbm_create_new_context,
   .destroy_context = dri_minigbm_destroy_context,
   .flush_with_flags = dri_minigbm_flush_with_flags,
   .create_image = dri_minigbm_create_image,
   .create_image_with_modifiers = dri_minigbm_create_image_with_modifiers,
   .create_image_from_fds = dri_minigbm_create_image_from_fds,
   .create_image_from_dma_bufs2 = dri_minigbm_create_image_from_dma_bufs2,
   .from_planar = dri_minigbm_from_planar,
   .destroy_image = dri_minigbm_destroy_image,
   .query_image = dri_minigbm_query_image,
   .map_image = dri_minigbm_map_image,
   .unmap_image = dri_minigbm_unmap_image,
   .query_dma_buf_modifiers = dri_minigbm_query_dma_buf_modifiers,
   .query_dma_buf_format_modifier_attribs =
      dri_minigbm_query_dma_buf_format_modifier_attribs,
};

PUBLIC const struct dri_minigbm_interface *
dri_minigbm_get_interface(uint32_t requested_abi_version,
                          uint32_t requested_mesa_version)
{
   if (requested_abi_version != DRI_MINIGBM_INTERFACE_VERSION ||
       requested_mesa_version != DRI_MINIGBM_MESA_VERSION)
      return NULL;

   return &dri_minigbm_vtable;
}
