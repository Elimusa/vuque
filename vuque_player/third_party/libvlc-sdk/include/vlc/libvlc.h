#ifndef LIBVLC_H
#define LIBVLC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int64_t libvlc_time_t;
typedef struct libvlc_instance_t libvlc_instance_t;
typedef struct libvlc_media_t libvlc_media_t;
typedef struct libvlc_media_player_t libvlc_media_player_t;
typedef struct libvlc_event_manager_t libvlc_event_manager_t;
typedef struct libvlc_event_t libvlc_event_t;
typedef int libvlc_event_type_t;
typedef void (*libvlc_callback_t)(const libvlc_event_t *p_event, void *p_data);

enum libvlc_event_e {
    libvlc_MediaPlayerEndReached = 0x109,
    libvlc_MediaPlayerEncounteredError = 0x10A,
    libvlc_MediaPlayerTimeChanged = 0x10D,
    libvlc_MediaPlayerPositionChanged = 0x10E,
    libvlc_MediaPlayerLengthChanged = 0x113,
    libvlc_MediaDurationChanged = 0x202,
    libvlc_MediaParsedChanged = 0x203
};

typedef enum libvlc_state_t {
    libvlc_NothingSpecial = 0,
    libvlc_Opening,
    libvlc_Buffering,
    libvlc_Playing,
    libvlc_Paused,
    libvlc_Stopped,
    libvlc_Ended,
    libvlc_Error
} libvlc_state_t;

libvlc_instance_t *libvlc_new(int argc, const char *const *argv);
void libvlc_release(libvlc_instance_t *p_instance);

libvlc_event_manager_t *libvlc_media_player_event_manager(libvlc_media_player_t *p_mi);
int libvlc_event_attach(libvlc_event_manager_t *p_event_manager,
                        libvlc_event_type_t i_event_type,
                        libvlc_callback_t f_callback, void *p_user_data);
void libvlc_event_detach(libvlc_event_manager_t *p_event_manager,
                         libvlc_event_type_t i_event_type,
                         libvlc_callback_t f_callback, void *p_user_data);

libvlc_state_t libvlc_media_player_get_state(libvlc_media_player_t *p_mi);

#ifdef __cplusplus
}
#endif

#endif
