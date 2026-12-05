#ifndef WAR_DIALOG_H
#define WAR_DIALOG_H

#include <stddef.h>
#include <stdint.h>

#define WAR_DIALOG_MAX_ITEMS 32
#define WAR_DIALOG_MAX_ARTS 16
#define WAR_DIALOG_MAX_TEXTS 32

typedef struct {
    uint16_t id;
    uint32_t offset;
    int16_t w;
    int16_t h;
} WarDialogArt;

typedef struct {
    uint16_t type;
    int16_t x;
    int16_t y;
    uint32_t text;
} WarDialogText;

typedef struct {
    uint16_t kind;
    uint16_t flags;
    int16_t x;
    int16_t y;
    uint16_t result;
    uint16_t code;
    uint16_t art;
    uint16_t art_pressed;
    uint32_t text;
    uint16_t id;
    uint16_t hotkey;
    int16_t w;
    int16_t h;
    uint16_t text_scale;
} WarDialogItem;

typedef struct {
    unsigned char *data;
    size_t size;
    int layer;
    int x;
    int y;
    WarDialogArt arts[WAR_DIALOG_MAX_ARTS];
    int art_count;
    WarDialogText texts[WAR_DIALOG_MAX_TEXTS];
    int text_count;
    WarDialogItem items[WAR_DIALOG_MAX_ITEMS];
    int count;
} WarDialog;

int war_dialog_load(const unsigned char *war, size_t war_size,
                    unsigned int id, WarDialog *dialog);
void war_dialog_free(WarDialog *dialog);
void war_dialog_set_origin(WarDialog *dialog, int x, int y);
int war_dialog_hit(const WarDialog *dialog, int mx, int my,
                   int origin_x, int origin_y);
int war_dialog_item_contains(const WarDialog *dialog, int index,
                             int mx, int my, int origin_x, int origin_y,
                             int margin);
const char *war_dialog_item_text(const WarDialog *dialog, int index);

#endif
