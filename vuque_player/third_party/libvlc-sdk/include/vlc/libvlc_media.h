#ifndef LIBVLC_MEDIA_H
#define LIBVLC_MEDIA_H

#include "libvlc.h"

#ifdef __cplusplus
extern "C" {
#endif

libvlc_media_t *libvlc_media_new_path(libvlc_instance_t *p_instance, const char *path);
libvlc_media_t *libvlc_media_new_location(libvlc_instance_t *p_instance, const char *psz_mrl);
void libvlc_media_release(libvlc_media_t *p_md);

typedef enum libvlc_media_parse_flag_t {
    libvlc_media_parse_local = 0x00,
    libvlc_media_parse_network = 0x01,
    libvlc_media_fetch_local = 0x02,
    libvlc_media_fetch_network = 0x04,
    libvlc_media_do_interact = 0x08
} libvlc_media_parse_flag_t;

int libvlc_media_parse_with_options(libvlc_media_t *p_md, libvlc_media_parse_flag_t parse_flag, int timeout);
libvlc_time_t libvlc_media_get_duration(libvlc_media_t *p_md);

typedef enum libvlc_meta_t {
    libvlc_meta_Title = 0,
    libvlc_meta_Artist,
    libvlc_meta_Album,
    libvlc_meta_Genre,
    libvlc_meta_Copyright,
    libvlc_meta_AlbumArtist,
    libvlc_meta_TrackNumber,
    libvlc_meta_Description,
    libvlc_meta_Rating,
    libvlc_meta_Date,
    libvlc_meta_Setting,
    libvlc_meta_URL,
    libvlc_meta_Language,
    libvlc_meta_NowPlaying,
    libvlc_meta_Searchable,
    libvlc_meta_TrackID
} libvlc_meta_t;

char *libvlc_media_get_meta(libvlc_media_t *p_md, libvlc_meta_t e_meta);
void libvlc_free(void *ptr);

#ifdef __cplusplus
}
#endif

#endif
