#ifndef LIBVLC_MEDIA_PLAYER_H
#define LIBVLC_MEDIA_PLAYER_H

#include "libvlc.h"

#ifdef __cplusplus
extern "C" {
#endif

libvlc_media_player_t *libvlc_media_player_new_from_media(libvlc_media_t *p_md);
void libvlc_media_player_release(libvlc_media_player_t *p_mi);
int libvlc_media_player_play(libvlc_media_player_t *p_mi);
void libvlc_media_player_pause(libvlc_media_player_t *p_mi);
void libvlc_media_player_stop(libvlc_media_player_t *p_mi);
int libvlc_media_player_is_playing(libvlc_media_player_t *p_mi);
libvlc_time_t libvlc_media_player_get_length(libvlc_media_player_t *p_mi);
libvlc_time_t libvlc_media_player_get_time(libvlc_media_player_t *p_mi);
int libvlc_media_player_set_time(libvlc_media_player_t *p_mi, libvlc_time_t i_time);
int libvlc_audio_set_volume(libvlc_media_player_t *p_mi, int i_volume);
int libvlc_audio_get_volume(libvlc_media_player_t *p_mi);

#ifdef __cplusplus
}
#endif

#endif
