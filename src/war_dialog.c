#include "war_dialog.h"

#include "war_archive.h"

#include <stdlib.h>
#include <string.h>

static uint16_t rd16(const unsigned char *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t rd32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t art_id_at(const WarDialog *dialog, uint32_t offset)
{
    int i;

    for (i = 0; i < dialog->art_count; i++) {
        if (dialog->arts[i].offset == offset) {
            return dialog->arts[i].id;
        }
    }
    return 0;
}

static void load_art_size(const unsigned char *war, size_t war_size,
                          WarDialogArt *art)
{
    size_t size = 0;
    unsigned char *data = war_load_resource(war, war_size, art->id, &size);

    if (!data || size < 4) {
        free(data);
        return;
    }
    art->w = (int16_t)rd16(data);
    art->h = (int16_t)rd16(data + 2);
    free(data);
}

static int16_t art_width(const WarDialog *dialog, uint16_t id)
{
    int i;

    for (i = 0; i < dialog->art_count; i++) {
        if (dialog->arts[i].id == id) {
            return dialog->arts[i].w;
        }
    }
    return 0;
}

static int16_t art_height(const WarDialog *dialog, uint16_t id)
{
    int i;

    for (i = 0; i < dialog->art_count; i++) {
        if (dialog->arts[i].id == id) {
            return dialog->arts[i].h;
        }
    }
    return 0;
}

int war_dialog_load(const unsigned char *war, size_t war_size,
                    unsigned int id, WarDialog *dialog)
{
    size_t res_size = 0;
    uint32_t off;
    int count = 0;

    if (!dialog) {
        return 0;
    }
    memset(dialog, 0, sizeof(*dialog));
    if (!war || war_size < 8) {
        return 0;
    }
    dialog->data = war_load_resource(war, war_size, id, &res_size);
    if (!dialog->data || res_size < 0x2a) {
        war_dialog_free(dialog);
        return 0;
    }
    dialog->size = res_size;
    dialog->layer = (int)rd16(dialog->data);
    dialog->x = (int16_t)rd16(dialog->data + 2);
    dialog->y = (int16_t)rd16(dialog->data + 4);

    off = rd32(dialog->data + 0x12);
    while (dialog->art_count < WAR_DIALOG_MAX_ARTS &&
           (uint64_t)off + 8 <= res_size) {
        int16_t art_id = (int16_t)rd16(dialog->data + off);

        if (art_id == -1) {
            break;
        }
        dialog->arts[dialog->art_count].id = (uint16_t)art_id;
        dialog->arts[dialog->art_count].offset = off;
        load_art_size(war, war_size, &dialog->arts[dialog->art_count]);
        dialog->art_count++;
        off += 8;
    }

    off = rd32(dialog->data + 0x22);
    while (dialog->text_count < WAR_DIALOG_MAX_TEXTS &&
           (uint64_t)off + 10 <= res_size) {
        uint16_t type = rd16(dialog->data + off);

        if (type == 0xffff) {
            break;
        }
        dialog->texts[dialog->text_count].type = type;
        dialog->texts[dialog->text_count].x =
            (int16_t)rd16(dialog->data + off + 2);
        dialog->texts[dialog->text_count].y =
            (int16_t)rd16(dialog->data + off + 4);
        dialog->texts[dialog->text_count].text = rd32(dialog->data + off + 6);
        dialog->text_count++;
        off += 10;
    }

    off = rd32(dialog->data + 0x26);
    while (count < WAR_DIALOG_MAX_ITEMS && (uint64_t)off + 0x1c <= res_size) {
        WarDialogItem *item = &dialog->items[count];
        uint16_t type = rd16(dialog->data + off);

        if (type == 0xffff) {
            break;
        }
        item->kind = type;
        item->flags = rd16(dialog->data + off + 2);
        item->x = (int16_t)rd16(dialog->data + off + 4);
        item->y = (int16_t)rd16(dialog->data + off + 6);
        item->result = rd16(dialog->data + off + 8);
        item->code = rd16(dialog->data + off + 0x16);
        item->text = rd32(dialog->data + off + 0x12);
        item->id = item->code;
        item->hotkey = rd16(dialog->data + off + 0x1a);
        item->art = art_id_at(dialog, rd32(dialog->data + off + 0xa));
        item->art_pressed = art_id_at(dialog, rd32(dialog->data + off + 0xe));
        if (type == 3 || type == 4 || type == 8) {
            item->art = 0;
        }
        if (type == 3 || type == 4 || type == 5 || type == 8) {
            item->art_pressed = 0;
        }
        item->w = art_width(dialog, item->art);
        item->h = art_height(dialog, item->art);
        count++;
        off += 0x1c;
    }
    dialog->count = count;
    return 1;
}

void war_dialog_free(WarDialog *dialog)
{
    if (!dialog) {
        return;
    }
    free(dialog->data);
    memset(dialog, 0, sizeof(*dialog));
}

void war_dialog_set_origin(WarDialog *dialog, int x, int y)
{
    if (!dialog) {
        return;
    }
    dialog->x = x;
    dialog->y = y;
}

int war_dialog_item_contains(const WarDialog *dialog, int index,
                             int mx, int my, int origin_x, int origin_y,
                             int margin)
{
    int x;
    int y;
    int w;
    int h;

    if (!dialog || index < 0 || index >= dialog->count) {
        return 0;
    }
    x = origin_x + dialog->items[index].x;
    y = origin_y + dialog->items[index].y;
    w = dialog->items[index].w ? dialog->items[index].w : 112;
    h = dialog->items[index].h ? dialog->items[index].h : 15;
    return mx >= x - margin && mx < x + w + margin &&
           my >= y - margin && my < y + h + margin;
}

int war_dialog_hit(const WarDialog *dialog, int mx, int my,
                   int origin_x, int origin_y)
{
    int i;

    if (!dialog) {
        return -1;
    }
    for (i = 0; i < dialog->count; i++) {
        if (war_dialog_item_contains(dialog, i, mx, my,
                                     origin_x, origin_y, 0)) {
            return i;
        }
    }
    return -1;
}

const char *war_dialog_item_text(const WarDialog *dialog, int index)
{
    if (!dialog || index < 0 || index >= dialog->count ||
        dialog->items[index].text >= dialog->size) {
        return "";
    }
    return (const char *)(dialog->data + dialog->items[index].text);
}
